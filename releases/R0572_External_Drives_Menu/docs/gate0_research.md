R0572 - GATE 0 RESEARCH: External Drives P3, the F12 menu's four tabs, the drive lights, the shipped image switched, the one sitting
=====================================================================================================================================

Release:   R0572 (External Drives P3; Roadmap v2.4 §9B *External Drives*; EXTERNAL_DRIVES_MILESTONE_STATE.md)
Branch:    r0572-gate0, from main f7e2a83e (R0570 frozen and merged); worktree /home/francesco/aminds-build/r0572-gate0-wt
Date:      2026-11-25
Model:     Opus 5.5 (claude-opus-5-5), the model this subagent was given. Gate 0 is Sonnet by the Gate Model Policy (rule 11; rule 13's
           last bullet keeps Gates 0, 1, 5 on Sonnet even in an escalated release): A RECORDED RULE-14 DEVIATION, as at P1 (R0570) and
           P2 (R0571). The model decision for Gates 1-5 is section 13; it is made once, here.
Kind:      research only. No src/ change, no ADR placed, no code, no build, no host run, no board step.
R0571:     P2 is RATIFIED (ADR-0092 and its specification, revision 2.1, texts at 5b5b084a; his answers at 14beab0c, branch
           origin/r0571-gate0) and NOT MERGED; its Gate 3 runs at the same time in another worktree, untouched by this release. P3 is
           researched on P2's ratified text (section 3).

Grades. [PRIMARY] an Authorized Technical Ground Truth passage (Manifest §4.3.1), here the AHRM in the project's ADCD 2.1 rendering
(/home/francesco/ahrm_adcd21/txt/, admitted 2026-09-21), node and line, sha256 pinned in section 4; [REPO] the repository at f7e2a83e,
file:line, or the branch named; [3P-CODE] the pinned FatFs source in third_party/; [INF] an inference, with its reason; [CONV] a
declared convention (a choice, not a fact); [HYPOTHESIS] a claim to be tested, with the test named; [ARITH] arithmetic on cited
figures. WinUAE and vAmiga were not consulted: no claim below needs them (section 4.3).

Citation shorthands. "G0-R0570 n" = releases/R0570_External_Drives_Profile/docs/gate0_research.md section n (which researched P3's
T1-T8 and I1-I5 ahead, 2026-11-24); "ADR-0092 Dn" = releases/R0571_External_Drives_Board/docs/adr_0092_draft.txt revision 2.1 on
origin/r0571-gate0; "spec-R0571 n" = releases/R0571_External_Drives_Board/specs/external_drives_board.txt revision 2.1 on the same
branch; "0086:n" = docs/adr/0086-disk-menu.md line n at f7e2a83e.


=====================================================================================================================================
1. SCOPE
=====================================================================================================================================

1.1 What P3 is (Roadmap v2.4 §9B, the P3 row and the acceptance; EXTERNAL_DRIVES_MILESTONE_STATE.md P3 row) [REPO]:
  (1) the F12 menu's four tabs on F1-F4, one per drive DF0-DF3; per tab the drive row, the catalogue, the status;
  (2) beside each tab's name a small floppy icon that is that drive's light: lit while its motor runs, blinking while the Amiga writes
      to it (the blink an Aminds addition), drawn only while the menu is open;
  (3) a drive outside the profile reads "not connected"; DF0 alone by default; DF1-DF3 connected by /aminds/drives.txt (P2);
  (4) the shipped image switched to AMINDS_EXT_DRIVES on (with the board-hash image, which the acceptance's DF1 row needs, 8.1);
  (5) the milestone's one sitting, four boots (his R4 b, R5 a), and the milestone's acceptance read on the image P3 ships;
  (6) the obligations carried to P3: spec 12.9 of R0570 (the hot loop on the XD board build; his "b: spostarlo a P3 (Recommended)"),
      R-XD-PERSIST, R-XD-MENUXD, R-XD-HOTLOOP, R-XD-HOTPLUG (read), R-0070-SWAP (read), R0571's X1 "a: niente menu fino a P3"
      (lifted here), R-XD-NOREQ, R-XD-CFGOFF, R-XD-USBXD, R-XD-BSS, R-XD-BOOTTIME, R-XD-BOOTORDER's board half, and R0570's two Gate 2
      obligations (the status-line field for twosel and pbon_sel3, C2-4; the XD image's banner token, N3-6) (section 10).

1.2 His request, verbatim (2026-11-24; Roadmap v2.4 line 4) [REPO]: "nel frattempo pensa pure a creare nel panello F12: 1. la gestione di
almento 4 floppy (pensavo ad un sistema tipo tab, selezionalbili con F1, F2, F3, F4). 2. accoanto al titolo del tab un piccolla icona a
forma di  floppy che indica in qualche modo (es. lampeggio intemittente?)  se Aminds sta leggendo/scrivendo sul floppy."

1.3 Not P3 (Roadmap v2.4 §9B Out of scope) [REPO]: an always-visible light with the menu closed; the Reference and the acceptance set;
non-standard drives; hot-plug (the configuration takes a reboot); write protect per diskette (R-DM-WPROT); the gesture
Ctrl + Left-Amiga + Left-Alt, which stays DF0's; any input change (no packet type, no firmware change, no input-filter change).
Floppies come only from ADFs on the SD card; USB is for the keyboard, mouse and joystick only (his "No per adesso va benissimo così").


=====================================================================================================================================
2. HIS ANSWERS, AND WHAT EACH ONE FIXES FOR P3
=====================================================================================================================================

| his answer (as received) | where recorded | what it fixes for P3 |
|---|---|---|
| "a: profilo di macchina (Recommended)" | Roadmap v2.4 §9B; risposte_roadmap.md | DF1-DF3 are checked board-against-host (boot 4), not by the Oracle; the Oracle stays on the DF0 profile (boots 2 and the host) |
| "a: solo DF0, gli altri a scelta (Recommended)" | same | with no drives.txt the shipped image composes DF0 alone; tabs F2-F4 read "not connected" until a configuration connects them |
| "a: motore, più segno di scrittura (Recommended)" | same | the light's signal: the drive's motor (AHRM node018F), plus a write mark that is ours, declared (R-XD-BLINK) |
| "a: solo nel menu, per ora (Recommended)" | same | the light is computed and drawn only while the menu is open; the closed picture, the frame hash and the closed-menu cost do not change |
| R4 "b: tre (Recommended)"; R5 with R1, R2 "a: sì, come proposto (Recommended)" | covering note | three releases, ONE sitting, at P3, of FOUR boots (settles R0570's S1: not asked again) |
| R3 "a: in parallelo ora (Recommended)" | covering note | P3 beside Native USB; the second of P3 and Native USB P4 to land re-reads rule L on an image carrying both |
| R6 "a: fino a tre, DF1-DF3 (Recommended)" | covering note | four tabs, F1 = DF0 ... F4 = DF3 |
| M1 "b: dietro un'opzione spenta (Recommended)" | R0570 risposte_roadmap.md | AMINDS_EXT_DRIVES off by default UNTIL P3; P3 is the release that switches it on |
| M4 "a: una convenzione dichiarata (Recommended)" | same | nothing new at P3 (twosel's counter is read on the status line, C2-4) |
| D-PBON "b: confermo la convenzione (Recommended)" | R0570 docs/gate2/risposte.md | nothing new at P3 (pbon_sel3's counter on the status line, C2-4) |
| 12.9 "b: spostarlo a P3 (Recommended)" | R0570 docs/gate3/risposte_gate3.md | P3 builds the XD board image it ships and explains the per-colour-clock function's object-code difference in its Gate 3 record; rule L at the sitting |
| B1 "a: un file /aminds/drives.txt (Recommended)" | R0571 docs/gate0/risposte.md | the menu tells an unconnected drive's user where it is connected (the file), not how to connect it live |
| B2 "b: sì, per DF1-DF3 (Recommended)" | same | DF1-DF3 can hold a diskette at power-on (boot 4's DF1 diskette); their power-on names are looked up by exact bytes, so a DF1-DF3 drive word is never FOREIGN (ADR-0092 D5.2) [REPO] |
| S1 "a: uno alla volta (Recommended)" | same | one swap countdown for the machine; a menu request for any drive while another's interval runs is REFUSED_PENDING (settles R0570's I5: not asked again) |
| S2, W1, H1 "a: sì, tutte e tre (Recommended)"; W1 re-confirmed "a: tutti entro il campo (Recommended)" | R0571 docs/gate0/risposte.md, docs/gate2/risposte.md | S2: an image is never loaded into a second drive, tested by identity before any eject (ADR-0092 D7.3): the menu needs an outcome row for it (section 6.6); W1: every drive written in a field reaches the card in that field (R-XD-PERSIST's cost); H1: P2 records the hot-loop comparison as information, P3 owns it |
| C-3 "a: si caricano comunque (Recommended)" | R0571 docs/gate2/risposte.md | DF1-DF3's power-on loads run even when DF0's fails: the menu can open on a machine with DF0 EMPTY and DF1 loaded |
| X1 "a: niente menu fino a P3 (Recommended)" | same | R0571 refuses AMINDS_EXT_DRIVES=ON with AMINDS_DISK_MENU=ON at configure (ADR-0092 D7.5, D10.3); P3 LIFTS the refusal with ADR-0086's amendment (R-XD-MENUXD closes) |
| "dobbiamo ridurre al minimo e all'essenziale i run sulla board" | standing rule | the sitting carries only rows the PC cannot decide (section 9) |
| "No per adesso va benissimo così" (USB for keyboard, mouse, joystick only) | his message | no USB storage; the catalogue stays /aminds/disks on the card |

Not asked again (each settled above): R0570's I1 (F1-F4 select the tab: his request itself), I5 (S1 a), S1 (R5 a); the language of
"not connected" (the Roadmap he approved writes the tabs' text as "not connected", §9B Objective and Acceptance, and every text of the
panel is English, am_disk_menu.c:475-528 [REPO]; [CONV] English kept; R0570's I4 is closed by that approval, and he may still change
it at ratification).


=====================================================================================================================================
3. WHAT P3 STANDS ON: R0570 (FROZEN) AND R0571 (RATIFIED, NOT MERGED)
=====================================================================================================================================

3.1 R0570 (P1), FROZEN 2026-11-24, merged at 4f87ec40 [REPO]:
  - am_machine_t carries ext[3] under AM_EXT_DRIVES (include/aminds/am_machine.h:147-155); the four PAL profile objects (:101-111); the
    unit entries insert/eject/writes-quiet/medium-id (:750-766).
  - ADR-0091 D6.2: "The read of a drive's light state (motor latch, last_write_cck) is DEFERRED to P3, its consumer (review N-8)"
    (docs/adr/0091-external-drives-profile.md:99). P3 therefore owns one new machine entry (section 7.2).
  - ADR-0091 D3.4 and spec 12.9 (moved to P3): the XD board build compiled and its per-colour-clock function compared with the
    default build's.
  - The host cost of the XD build: +0.61 % for the DF0 profile, +2.31 % with DF1-DF3 attached (R-XD-NUMBERS, closed at R0570's Gate 3,
    releases/R0570_External_Drives_Profile/docs/gate3/kickstart_record.md) [REPO]. The board was not measured.
  - The XD build's DF0 profile is proved equal to the default library at every barrier and in its bus trace (R0570 spec 12.2-12.4,
    gate4_record.md items 1-2, as ADR-0092 D8.4 cites them) [REPO].

3.2 R0571 (P2), RATIFIED 2026-11-24 ("a: ratifico (Recommended)"), Gate 3 in progress, NOT MERGED. P3 depends on these of its decisions
(ADR-0092 revision 2.1) [REPO, origin/r0571-gate0]:
  P2-1  D2: /aminds/drives.txt, `external N` (0-3) and `dfK NAME`; strict; any refusal gives a500_pal with one `[XD] drives.txt:` line.
        The menu's "connected" set is the profile's ext_drives, fixed for the machine's life.
  P2-2  D3: the profile chosen before the composition (the boot stop; guest_set_machine_profile); the SD lines print before the banner in
        an XD image. P3 ships this boot order for the first time (R-XD-BOOTORDER's board half, read at boots 1-4).
  P2-3  D4: one storage load record per drive; a file's identity is its first data cluster (am_storage_identify, a card stop: an open
        and a close).
  P2-4  D5: a medium, a mirror, a card record per connected drive; DF1-DF3's power-on diskettes by exact-byte catalogue lookup, a
        failure leaving the drive connected and EMPTY (so no FOREIGN for DF1-DF3); C-3 a.
  P2-5  D6: per-drive publish and persist, every drive within its field (W1 a).
  P2-6  D7.1: ONE countdown (g_swap) with a target-unit word g_swap_unit; a request for any drive while it runs is refused.
  P2-7  D7.1a: "DF0's menu state is DF0's": a DF1-DF3 swap never writes the catalogue's `current` or g_df0_drive; ADR-0086 D7.2 and D7.6
        ANNOTATED for XD images (REFUSED_PENDING with another drive's swap pending leaves DF0 in, `current` on prev).
  P2-8  D7.2-D7.4: the identity words g_xd_ident[4]; the one-image rule tested BEFORE any eject, "for every request, between the take
        and ks_disk_swap" (D7.3); the gesture's S2 a refusal `[R0571] disk change NOT taken: <name> is in DF<k>`.
  P2-9  D7.5 and D10.3 (X1 a): XD + menu refused at configure until P3, "P3 lifts the refusal with ADR-0086 A3".
  P2-10 D7.6: no board requester for DF1-DF3 in P2 (R-XD-NOREQ); the hash image refuses every swap on every drive (R-0070-SWAP).
  P2-11 D8: DF0's lines byte for byte today's; `df<K>` in every DF1-DF3 line; `[BM] df<K> medium_id=` in the hash image;
        board_compare.sh CAPTURE ROM ADF [DF1_ADF ...] (boot 4's replay).
  P2-12 D9: the .bss bound restated; main.c's size assertions gain the XD arm (5,099,392 with AM_CORES); H1 a records the hot-loop
        comparison as information, "the obligation stays P3's, on the image P3 ships".
  P2-13 D10: everything under AM_EXT_DRIVES; the default images cmp-identical; drives.txt ignored by the shipped image until P3
        (R-XD-CFGOFF).
  P2-14 D13: R0568 lands first, then R0571; integration serial (rule 4).
  P2-15 "P3's obligations from this ADR" (ADR-0092, the section of that name): lift D10.3 and give the menu its row for "in DF<k>"; the
        menu's row and text for REFUSED_PENDING when another drive's swap is pending; wire the tabs to D7's per-drive swap; read on the
        board the boot stop, the boot time, a two-drive write, rule L with the larger .bss, 12.9 on the shipped image; analyse
        AMINDS_USB_HOST with AMINDS_EXT_DRIVES (R-XD-USBXD); R0570's two carried obligations.
  Consequence: P3's Gates 0-2 can run on P2's ratified text; P3's Gate 3 is cut on main AFTER R0571's freeze-merge (Freeze Before
  Progress, Roadmap §10; rule 4), and re-checks its regions against R0571's final text. If R0571's Gate 3 or 4 changes a decision
  above by a dated correction, P3's Gate 1 text follows it [CONV].


=====================================================================================================================================
4. SOURCES (GATE0_RESEARCH_PROTOCOL.md: Family A completeness, Family B weighting)
=====================================================================================================================================

4.1 The mechanisms P3 decides on, and their sweeps. Corpus: /home/francesco/ahrm_adcd21/txt/*.txt, `LC_ALL=C /bin/grep -a -l -i -E`
(A-iv-bis). R0570 swept 'activity light', '\bLED\b', 'MTR', 'MOTOR', 'SEL[123]', 'DSKLEN' for the light and the write
(releases/R0570_External_Drives_Profile/docs/gate0/sources_r0570.md section 1) [REPO]; those dispositions stand and are not repeated.
Added by this record (run 2026-11-25):
  pattern             hits                          disposition
  'function key'      0003 0006 019B                019B USED (4.2); 0003:48 and 0006:42 "10 function keys" (feature lists, agree)
  '\bF1\b'            017A 019B                     017A USED (4.2, the matrix, F1 (50), F2 (51)); 019B USED
  'activity light'    018F                          USED (4.2), re-read, unchanged from R0570
No other register or signal is decided by P3: the tabs, the panel, the blink and the switch are the project's own HAL constructs, whose
sources are the repository's ratified ADRs (ADR-0086, ADR-0091, ADR-0092) [REPO].

4.2 The primary passages P3 rests on [PRIMARY]:
  - node019B (sha256 092c81597ed51ee9e97be83ed49f7e7f1ce8d822979efdee66c72e4ecf93f982), line 31: "50-59   Function keys F1-F10";
    with :18-30 Return 44, Escape 45, Cursor up 4C, down 4D, right 4E, left 4F (the menu's keys today, am_disk_menu.h:62-68 [REPO]).
  - node017A (sha256 9fedb90cf2dc8420c369ebc35ae00ed689876c59c5c0dbc86dafc1ea0554b40a), :33-39: the matrix's F1 "(50)", F2 "(51)".
  - node018F (sha256 b40b20df5e7cfe0acc31469f1c04d386e69b1a546783eae1af70717b16b6b223), :50-53: "the motor signal at the time its
    select signal turns on.  The disk drive motor will stay in this state until the next time select turns on.  DSKMOTOR* also
    controls the activity light on the front of the disk drive."
  - node0114 (sha256 4d6b6de73d29c0d3e93190199048622e2e914c264f3f4d68290da22015518437): "4   MTR0D*(led)" (the internal drive's LED
    pin carries DF0's own motor line) (docs/research/osd_drives/sources_ground_truth.txt A4) [REPO].
  - node01AA: "Data is written only to selected drives" (R0570 sources_r0570.md; G0-R0570 4.1) [REPO].
  The repository agrees: the keymap sends HID F1-F4 (0x3A-0x3D) as 0x50-0x53 (src/hal/usbhid/am_keymap.c:50-51) [REPO]; the host
  function table maps F12 alone (src/hal/usbhid/am_hostmap.c:18, `map[HID_USAGE_F12] = AM_PKT_HOST_MENU`) [REPO].

4.3 Weighting (Family B).
  - The light following the motor: one Authorized sentence (node018F) and one pin label (node0114) agree; neither is a tally, both bear
    directly on the claim. That an EXTERNAL drive's light follows its OWN latched motor is a reading [INF] (G0-R0570 3.2; R-XD-LIGHT):
    node01AA gives every external drive a D flip-flop clocked by its own select, and node018F ties the light to DSKMOTOR*; no sentence
    names the external drive's light wiring. The A500 case's front LED wiring and the light's colour are UNSOURCED (G0-R0570 3.3).
  - The write blink has no source and is not claimed as hardware (R-XD-BLINK): an Aminds addition, by his answer.
  - What a write IS for the light: the drive's own stored word (am_drive.c:605-619, last_write_cck = now at each stored word; the drive
    stores only selected, spinning and loaded, G0-R0570 4.2) [REPO]; DSKLEN's WRITE bit is set while idle (node0192, per G0-R0570 4.1) and
    DSKBYTR's DISKWRITE names no drive (node0193), so neither is used [PRIMARY via R0570's record].
  - Emulator sources (WinUAE, vAmiga, admitted hypothesis-grade): not consulted; the light is drawn in our menu, not modelled in the
    machine, so no emulator behaviour could weigh on it.

4.4 Third-party code: FatFs's name parser ends a name at the first character below 0x20 (third_party/fatfs/ff.c:2916, "if (wc < ' ' ||
IsSeparator(wc)) break;", and :2921) and rejects 0x7F in a long name (:2917) [3P-CODE]. Consequence used in 7.4: a catalogue name
holding a byte below 0x20 cannot be opened as written [INF from the parser]. Whether f_readdir can hand such a name to the catalogue
from a non-conforming volume was not checked; am_disk_select_add tests only the length (am_disk_select.c:65-67) [REPO].


=====================================================================================================================================
5. THE MENU TODAY, AND HOW F1-F4 REACH IT
=====================================================================================================================================

5.1 The path of a key [REPO]. RP2040 (or, from Native USB P4, the Pi's core-3 producer) -> the keymap (src/hal/usbhid/am_keymap.c) ->
an Amiga raw code in a MAKE/BREAK packet -> am_input_bridge -> kbd_input.c's sink_event -> am_disk_menu_filter_key, which, while the
menu is OPEN or INSERTING, withholds every key from the guest (am_disk_menu.c:222-237; ADR-0086 D2.5, 0086:118), and on a MAKE while
OPEN calls dm_key (am_disk_menu.c:141), whose `default:` ignores the code (:185, "ignored by the menu, still withheld from the guest").
F12 is a HOST packet (ADR-0086 D1), not a key.
So F1-F4 (0x50-0x53) ALREADY arrive at dm_key while the menu is open and are ignored there. P3 adds four cases to dm_key and nothing
to the filter, the bridge, the port, the packet or the firmware (Roadmap v2.4 §9B "Any input change: ... F1–F4 are the menu's only
while it is open") [REPO].

5.2 Conflicts with the Amiga side [REPO; INF]:
  - Menu CLOSED: F1-F4 pass to the guest unchanged (the closed filter is the identity for a MAKE, am_disk_menu.c:207-210). No change.
  - Menu OPEN: the guest receives no key at all (D2.5), so no guest use of F1-F4 can be disturbed; the guest's view of F1-F4 is a key
    it never saw pressed, and the filter's rules already cover it: a code made while open becomes owned (am_disk_menu.c:228-234), so if
    F2 is still held when the menu closes, its later BREAK is dropped (D2.6, 0086:119: "a release of a key the guest never saw pressed
    is dropped").
  - Before the first view after an open, every key but F12, Esc and RESET is ignored (D3.2, 0086:128; am_disk_menu.c:146-151): an
    F-key pressed in that first field is lost, as an arrow is today [REPO]. While INSERTING, every key but RESET is ignored (D3.5,
    0086:138): no tab change during a take (at most about 0.96 s, 0086:138) [REPO].
  - Ctrl-Amiga-Amiga while open closes first (D2.7) whatever the tab.
  - Native USB P4 changes WHO produces the packets (the virtual wire), not the keymap's values (ADR-0034 A2: the keymap is the virtual
    keyboard MCU's, src/hal/usbhid/, shared by both producers) [REPO]. F1-F4 reach the menu identically under B and D [INF from the
    shared unit].

5.3 The panel today [REPO]: 80 x 16 cells (am_disk_menu.h:51-54); row 0 the title " DF0: choose a diskette" with the position n/N right
at cell 78 (am_disk_menu.c:475-477); row 1 the drive row; rows 2 and 13 rules; rows 3-12 the list, 10 a page; row 14 the status; row 15
the help (:528, "Up/Down move  Left/Right page  Return insert  Esc/F12 close", 59 cells). Attributes are PER ROW (TEXT, BAR, RULE;
am_fb_rpi4.h:136-138; fb_panel_draw_row, am_fb_rpi4.c:1249-1272): there is no per-cell colour today. The font: 96 glyphs, 0x20..0x7E
plus a substitute for every other byte (am_menu_font.h; am_menu_font_glyph, am_menu_font.c:977-983), drawn under ADR-0086 D5.3's
provenance procedure (src/hal/rpi4/am_menu_font.txt:1-80), generated by tools/gen_menu_font.py. The palette: Workbench 1.3's four
colours, an observation (am_fb_rpi4.h:125-134).

5.4 The cost today [REPO]: menu closed, nothing in fb_on_line (A1.5, 0086:571) and ks_menu_step's closed path is a poll and two tests
(main.c:3181-3272); menu open, the copy is ADDED on 128 covered lines, +340..375 us a field computed, +170..215 us measured on the board
(R0564 freeze, boot 2, releases/R0564_Disk_Menu/docs/gate5_freeze.md:33); any render bounded by the whole panel, 170-187 us at x1,
340-375 us at x2 (D4.6, 0086:152). Rule L with the menu open held at R0564 boot 4: t = 35 -1,173 us, t = 40 -1,756 us (gate5_freeze.md:35);
the latest shipped reading, R0565 c3 (menu never opened): all 79 windows, worst t = 110 -2,385 us
(releases/R0565_Games_Corrections/docs/gate5_freeze.md:23) [REPO]. Rule L is lead_min_us >= -5,000 us in every window (R0558).


=====================================================================================================================================
6. DESIGN SPACE (a): THE TABS
=====================================================================================================================================

6.1 Layout. Row 0 becomes the tab row; rows 1-15 keep their roles for the SELECTED tab's drive (G0-R0570 T2) [CONV, proposed]:
    " F1 DF0 #  F2 DF1 #  F3 DF2 #  F4 DF3 #                                  12/31"
  (each "#" the drive's light cell, section 7; the position n/N kept right-aligned at cell 78, about 41 + 7 cells of 80 used [ARITH]).
  Marking the selected tab, three forms:
  (i)  an inverse span over the selected tab's cells, the cursor bar's colours (index 0 on 3): a per-row span [c0, c1) beside the row's
       attribute, read by fb_panel_draw_row (am_fb_rpi4.c:1249); a change in the render path only, not in fb_on_line (T-ID unaffected,
       A1.7) [INF from the code];
  (ii) text only, brackets "[F2 DF1 #]" against " F1 DF0 # ": no renderer change; weaker to the eye;
  (iii) (i) plus a lit light in a colour of its own (orange, COLOR03): a per-cell colour, more renderer change, and an orange light is
       invisible inside an orange (selected) span unless the span's colours change.
  Proposed (i), with the light drawn as SHAPE only (7.4), so the selected tab and the light never fight over a colour. His (Question 1).

6.2 What a tab shows [CONV, proposed]:
  - connected drive (unit <= ext_drives): row 1 "DF<k>: <name>" | "DF<k>: empty" | "DF<k>: empty - <name> is being inserted" |
    (DF0 only) "DF0: <name> (not in the catalogue)" (FOREIGN); the list is the ONE catalogue (/aminds/disks), the same for every drive;
    Return inserts the entry under the cursor into THIS tab's drive;
  - unconnected drive (unit > ext_drives): row 1 "DF<k>: not connected (/aminds/drives.txt, then restart)"; no list rows; Return does
    nothing (like an empty catalogue today, D7.2, 0086:201); the light cell blank. The tab is still selectable, because the acceptance
    says "tabs F3 and F4 read 'not connected'" (Roadmap v2.4 §9B Acceptance) [REPO]; "then restart" because the profile is fixed for the
    machine's life (ADR-0020 D1; R-XD-HOTPLUG) [REPO].
  - the help row: "F1-F4 drive  Up/Down move  Left/Right page  Return insert  Esc/F12 close" (72 cells) [ARITH].

6.3 What F1-F4 do: select the tab (his request). Per tab the cursor is placed as the first view places it today (D3.2, 0086:128): on the
drive's entry when that drive's word is CATALOGUED, else on entry 0; a tab change re-places it, so the cursor is a function of the tab
and the view, no per-tab cursor memory [CONV, proposed; the smallest state]. Pressing the selected tab's key again does nothing.
Which tab F12 opens on: always DF0 (today's behaviour, DF0 the default drive) or the last tab used since power-on (fewer keys when
working with DF1). His (Question 3).

6.4 The list's marks [CONV, proposed]. An entry held by ANOTHER connected drive is drawn with a suffix, "  <name>  (in DF1)", by
dm_put3's existing cut rule (am_disk_menu.c:409), so the user sees before Return what S2 a will refuse. The mark compares catalogue
INDEXES (each drive's `current`, 6.5): exact, cheap, no card read, because one directory cannot hold two names that differ only in case
(0086:187; FatFs's case-insensitive lookup, ADR-0092 Context 6) [REPO]. It is display only: the refusal itself stays the identity test
of ADR-0092 D7.3 at the take, which also catches DF0's FOREIGN power-on name (a compile-time name differing in case from its entry)
[REPO; INF]. Alternative: no mark; Return refuses with the status text alone. His (Question 4).

6.5 The hand-off words gain a drive (ADR-0086 D3.4's model kept: one writing group per member, the owner tags, the two cross-group
reads) [CONV, proposed; Gate 1's text]:
  - [host]: `tab` (0-3); the request word carries the unit beside the index (e.g. (seq << 16) | (unit << 14) | (index + 1), the index
    bound 256 fits 9 bits [ARITH]; the packing is Gate 1's);
  - [driver] view: count; per unit: connected, the drive word, `current`, busy (this unit's interval running), the light state
    (section 7); `place` per unit. About 4 x 8 bytes [ARITH], written once a field while the menu is not closed, as today.
  - main.c [driver] words: g_df0_drive and the catalogue's `current` stay DF0's (P2-7); per DF1-DF3 a drive word (CATALOGUED or
    EMPTY only, P2-4) and a catalogue index, written at the power-on insert, at the arm and at the insert/refusal of that unit's swap,
    beside P2's g_xd_ident[] (spec-R0571 7.3). check_component_observation.sh row (13) pins their writers as it pins g_df0_drive's
    (0086:136, 0086:215) [REPO].

6.6 The outcomes (D7.2's table extended; Gate 1's text) [CONV, proposed]:
  - every existing outcome per drive, its texts naming DF<k> ("load failed: DF1 is empty", ...);
  - REFUSED_PENDING with ANOTHER drive's interval running (S1 a): status "DF<j>: empty - <name> is being inserted", j the pending
    unit, the drive asked for unchanged and its `current` unchanged (P2-7's reading, made the menu's row here, as P2-15 asks);
  - NEW REFUSED_INDRIVE (S2 a): "<name> is in DF<j>", nothing ejected (the test precedes the eject, ADR-0092 D7.3);
  - NEW REFUSED_IDENT (an identify that fails, a card error): "cannot read <name> on the card" (ADR-0092 D7.4's `cannot identify`);
  - SAME per drive: the drive word CATALOGUED, its interval not running, the index its `current`;
  - REFUSED_HASH for every drive in the hash image (R-0070-SWAP unchanged).
  The take for any unit follows D7.1's rule (the first sight on live facts, else the Inserting frame or the 6-field bound); the
  identify is one more card stop inside the take, before the eject, in the same no-field interval as the load (ADR-0092 D7.4).

6.7 What does not change (proposed): the filter (D2), the HOST packet (D1), the panel's geometry, buffers, latch and switch (D4, A1),
the font's procedure (D5.3), the catalogue (D6, A2), fb_on_line (T-ID), the gesture (DF0's, ADR-0092 D7.4's refusal), the hash image's
refusal.


=====================================================================================================================================
7. DESIGN SPACE (b): THE DRIVE LIGHT
=====================================================================================================================================

7.1 The signal (his "a: motore, più segno di scrittura").
  - Lit: the drive's motor LATCH, am_drive_t.motor (include/aminds/am_drive.h:166, "the motor latch, taken at SEL0*'s falling edge";
    per unit since R0570) [REPO], following node018F [PRIMARY] and the latched-per-drive reading [INF] (R-XD-LIGHT).
  - Written: the drive's own last_write_cck advanced, i.e. a word stored on THAT drive (G0-R0570 4.3, candidate W3) [REPO]. W1 (the
    controller's DMAON+DISKWRITE) names no drive; W2 (`recording` at the boundary) misses a write that starts and ends inside a field.
  - Read: "the Amiga is reading" is NOT a separate signal: the light lit (motor) covers it, as the A500's does (node018F); a read-only
    blink would have no source and no per-drive signal [INF] (the controller's read DMA names no drive either).

7.2 The read. ADR-0091 D6.2 deferred it to P3. Options:
  (r1) a read-only machine entry with a unit, beside am_machine_disk_writes_quiet_unit (am_machine.h:761), returning the motor latch
       and last_write_cck (between steps, writes nothing; G0-R0570 4.4) [proposed]: one function in src/machine/am_machine.c under
       AM_EXT_DRIVES, an ADR-0091 amendment (A1). last_write_cck alone is already returned by writes_quiet_unit (am_machine.c:1202-1227),
       but that entry also queries the chipset's write state; the light needs neither its pending test nor its generation;
  (r2) main.c reads m->ext[k].motor directly, as guest.c's status line reads m->drive.motor (guest.c:1299-1300) [REPO]: no machine
       change, but a driver reading machine members, against the rule am_machine.h states for medium_id ("A driver reads it here, never
       from the struct", :745) [REPO]. Rejected as proposed.
  The read runs in ks_menu_step's driver group, on core 0 at the field boundary, ONLY while the menu is not closed (his "solo nel menu"):
  the closed path stays today's poll and tests (main.c:3219: the view is written only when open or shown) [REPO]. With the menu closed
  nothing is read, so the shipped picture, the frame hash and the closed-menu cost are untouched by the light [INF from the code].

7.3 Timing, with no per-line cost. Everything is per FIELD, in the driver, while open; nothing is per line, nothing touches fb_on_line:
  - written(k) = the drive's last_write_cck lies within the last H fields. Two ways [Gate 1's]: a stateless clock window (the boundary's
    colour clock minus last_write_cck below H fields' worth), which is right at the first view after an open (a write just before F12
    shows at once); or a per-drive stamp compared field to field, which misses writes made in the H fields before the open. Proposed:
    the window. Its constant (colour clocks per field: 227 x 313 = 71,051 for R0565's non-interlaced fields [ARITH], two field lengths
    exist) is Gate 1's to state, or the driver's own field count used instead.
  - the icon: OFF (motor latch 0); LIT (motor 1, not written); BLINK (motor 1 and written): LIT and a WRITE form alternate every K
    fields, the phase taken from the driver's own field count g_dm_fields (main.c:1840) so every tab blinks in step.
  - K and H: R0570 proposed K = 4, H = 8 (I2 (a)): a half-period of 4 x 19,967 us = 79.9 ms, about 6.3 toggles a second [ARITH on
    AM_KS_FIELD_US, main.c:1731]; one track's write lasts about 0.2 s, about 10 fields (G0-R0570 4.3 [ARITH on an INF]), so at least two
    toggles a track. (b) K = 8, H = 16: calmer, half the renders. His (Question 2), with I3 (whether the help row declares the blink).
  - The cost: an icon change re-renders the tab row only: one text row, 11-12 us at x1, 21-23 us at x2 (D4.6, 0086:152; G0-R0570 T7)
    [REPO; ARITH], at most once every K fields per buffer while blinking, plus the other buffer's copy at its next render; against
    rule L's margin (R0564 boot 4's menu-open worst -1,756 us against -5,000 us) it is about 1 % of the remaining 3,244 us [ARITH]. Four
    unit reads a field (one call each) [INF: negligible against the 16-row compose ks_menu_step already runs every open field].

7.4 Drawing it with the project's font.
  - Glyphs: three 8x8 cells (OFF, LIT, WRITE), drawn by the project in am_menu_font.txt's form under ADR-0086 D5.3: rules first,
    drawn with no font file or icon image opened, generated by gen_menu_font.py, compared by font_compare.py against the installed 8x8
    fonts, approved by him (Question 5 on when). One cell per light keeps the tab row short; a two-cell icon is the alternative if one
    cell reads poorly on his screen (Gate 3's draft decides, his eye judges).
  - The code collision (G0-R0570 T6). Every byte outside 0x20..0x7E draws the substitute (am_menu_font.c:977-983), and the catalogue
    keeps the bytes of the names (D5.1). Proposed: the three glyphs at codes 0x01-0x03, which a name cannot usefully hold (FatFs ends a
    name at a byte below 0x20, ff.c:2916, so such an entry could never be opened) [3P-CODE; INF]; and, so that no name can draw a light,
    the composer writes every name byte below 0x20 as AM_DM_CELL_CUT (0x7F), which draws the same substitute glyph it draws today: the
    pixels of every row are unchanged for every name [INF from am_menu_font_glyph; Gate 3 proves it against a pinned copy, as A2's H3
    did]. gen_menu_font.py's "96 glyphs in order" rule (tools/gen_menu_font.py:8-14) grows to 99, a declared change. Alternative: a
    separate per-row icon overlay outside cell[] (no code shared with names; more renderer code).
  - Shape only, in the row's or the span's colours (6.1 (i)): the light's colour is unsourced (G0-R0570 3.3), so a colour would be
    decoration, not fidelity [INF].
  - What it shows when the menu opens: the first view written after the open carries the light state read at that field boundary, so
    the first drawn panel shows the motor as it is, and (with the clock window) a write in the last H fields [INF from D3.2's first-view
    rule, 0086:128].


=====================================================================================================================================
8. DESIGN SPACE (c): THE SHIPPED-IMAGE SWITCH
=====================================================================================================================================

8.1 What turns on. AMINDS_EXT_DRIVES's default becomes a COMPUTED default, as AMINDS_SMP_CORES's (src/hal/rpi4/CMakeLists.txt:270-287)
and AMINDS_DISK_MENU's (:320-326) are [REPO]. The acceptance needs it in TWO images: the shipped F (boots 1, 3) and the board-hash H
(boots 2, 4: the DF1 profile is chosen from the card, so H must read drives.txt) [INF from the acceptance]. Proposed: ON wherever the
menu is ON (every Kickstart-ROM image except the calibration image, :322-323), so the menu and the tabs never exist apart [CONV]. A
build directory keeps its first computed value (CMake caches options, :280) [REPO]: every image of the sitting is built in a fresh, named
directory. The option's declaration moves above the point where `_img_cfg` freezes (CMakeLists.txt:479, the warning at :464-467), so the
banner announces the drives (`ext-drives=on`), N3-6's obligation [REPO].

8.2 Identity and the rollback.
  - The shipped bytes change: a new kernel8-r0572-shipped.img at the freeze. The rollback is the shipped file at P3's opening,
    kernel8-r0569-shipped.img (unless another release replaces it first), kept in the delivery directory through the sitting, the
    file itself, as ADR-0086 D8.2 made its own (0086:224) [REPO].
  - Whether -DAMINDS_EXT_DRIVES=OFF must still rebuild today's shipped image byte for byte after P3 is a choice: (a) P3's menu code also
    under AM_EXT_DRIVES, so OFF = the pre-milestone images (cmp), as R0543 kept for -DAMINDS_SMP_CORES=OFF; cost: the menu unit carries
    two shapes (#ifdef) until a later release retires them; (b) the OFF build kept compiling but not byte-identical; the rollback is
    the file alone; cost: no build reproduces the old image once the file is lost. His (Question 7).

8.3 Memory.
  - am_machine_t grows from 5,060,736 to 5,099,392 bytes (+38,656) in the cores image (R0570's hotloop record, as ADR-0092 D9.2 cites it)
    [REPO]; .bss grows by about 8.2 MB (three media and I/O units, 8,152,692 B, plus about 42 KB of load records; ADR-0092 Consequences)
    [REPO; ARITH]; kernel8.img does not grow (NOLOAD) [REPO via ADR-0092]. The bound is P2's restated check_rpi4_boot_image.sh
    (tools/check_rpi4_boot_image.sh:197 today; ADR-0092 D9.1). P3's own additions are a few hundred bytes of [driver] words and 24 B of
    glyphs [ARITH].
  - Guest memory with the DF0 profile: unchanged (887,224 B free, the XD DF0 profile, R0570 kickstart_record.md; the profile proved equal
    at every barrier) [REPO]. With DF1 connected: 864,112 B (about 23 KB a drive) [REPO]: what he will see in boot 3.

8.4 Rule L and the code shape. Two things change on core 0 at once, and only the board can read them:
  - the machine: the merged earliest-boundary compare and the external units in the bus process (R0570; +0.61 % host time, DF0
    profile) [REPO]; data placement: +8.2 MB of .bss and a larger am_machine_t (R-XD-BSS) [REPO];
  - the code shape: check_cck_structure.sh --verify (report-only; ADR-0023 D-A3.8 item 4) [REPO] compares enter_one_cck.part.0 with the
    base; with the merged compare it is expected to read DIFFERS [HYPOTHESIS; test: the check on P3's F image at Gate 3]. D-A3.8 item 4
    then requires a Spooky Town rule-L row in the sitting plan (releases/R0563_Eon_Interrupt_Sampling/tests/target/
    check_cck_structure.sh:35-37) [REPO]: boot 1 is that row.
  - Spec 12.9 (R-XD-HOTLOOP): P3 builds the image it ships and records the object-code comparison of enter_one_cck (or what GCC inlines
    it into) against the default build's, the difference explained in Gate 3's record; R0571's H1 script is reused [REPO, P2-12].
  - The menu's own LTO effect: adding code to the menu moved inlining in unedited core-0 functions at R0564 (A1 Context 7, 0086:528-536)
    [REPO]; T-ID (check_fb_on_line_identity.sh) still guards fb_on_line, boot 1 guards the rest, as at R0564.
  - The precedent that this matters: R0563 (D-A3.8, a GCC layout of the per-colour-clock function) and R0565 (boot 1 failed t = 10 at
    -9,905 us before D-A3.1) both failed rule L on code shape with the work unchanged [REPO]. Hence: a rule-L failure on boot 1 returns
    P3 to Gate 1 with the structure check and the 12.9 comparison as its evidence, the R0563/R0565 path [CONV, proposed].

8.5 The refusals. R0571's XD + menu refusal (D10.3) is lifted (R-XD-MENUXD closes). R-XD-USBXD (AMINDS_USB_HOST with AMINDS_EXT_DRIVES
neither refused nor analysed; owner P3): Native USB's option is OFF by default until its P6 (NATIVE_USB_INPUT_MILESTONE_STATE.md) [REPO;
the option exists on r0568-gate0, not on main], so P3's shipped image does not carry both; P3's Gate 1 states the combination's .bss and
core-0 cost by arithmetic and either refuses it at configure until an image carrying both is planned, or admits it; the rule-L reading
of an image carrying both is owed by the second of P3 and Native USB P4 to land (his R3 a) [REPO; CONV, proposed: refuse until then].


=====================================================================================================================================
9. DESIGN SPACE (d): THE SITTING, FOUR BOOTS, ONLY WHAT THE PC CANNOT DECIDE
=====================================================================================================================================

9.1 What the PC decides (no board row): the composer's 16 rows for every tab, state and outcome (R0564/R0569's T-MENU method); F1-F4,
the tab state and the cursor's placement (T-FILTER's harness extended); the outcomes per drive, the one-image refusal, REFUSED_PENDING
for another drive (T-SWAP's harness with P2's per-drive swap); the light's logic against a model run that writes DF1 (Kickstart on the
model, R0570's method; the motor latch and last_write_cck sequence -> the icon sequence); the glyphs' generation and comparison; the
panel's pixels (T-PANEL) and a rendered preview of the panel for his eye (Question 5); the card's write-back per drive (P2's fake card);
the host Oracle at epsilon = 0 on the three titles with the DF0 profile on the XD build; two runs of a DF1-DF3 profile identical at every
barrier (R0570); board_compare.sh's DF1 replay on host captures (P2); T-ID; check_cck_structure.sh; the .bss bound; the verify.
After the sitting, also on the PC: whether the written diskette changed on the card (its file read in place against its pre-sitting
sha256), and board_compare.sh on boot 4's capture.

9.2 What only the board can say, the four boots (his R5 a; the Roadmap's board plan) [REPO; proposed table, his rule
aminds_sitting_table_kernel_log_outcome: kernel / log / outcome]:

| boot | kernel | card | log | outcome to verify |
|---|---|---|---|---|
| 1 | F, kernel8-r0572-c1-f.img (XD on by default) | no /aminds/drives.txt | r0572_c1_f_spooky.log | Spooky Town: rule L (lead_min_us >= -5,000 us, throttled 0) in every window, the menu closed, then opened once in the heavy phase (t = 30-50, R0564 boot 4's place) and closed; `[XD] drives.txt: absent - profile a500_pal`; the SD lines before the banner (R-XD-BOOTORDER); the banner names ext-drives=on |
| 2 | H, kernel8-r0572-c2-h.img (XD on) | no drives.txt | r0572_c2_h_wb13.log | Workbench 1.3, board-hash form: board_compare.sh PASS (the board Oracle on the DF0 profile) |
| 3 | the same F kernel as boot 1 | drives.txt: `external 1`, `df1 <NAME>` | r0572_c3_f_wb13_df1.log | his eyes: F12; F2 shows DF1 with NAME; F3, F4 read "not connected"; from F2 a DISPOSABLE diskette D chosen and Return; its volume on the Workbench; F2's light lit while DF1 spins, off after; a file copied to D: F2's light blinks; the icon approved on his screen; the status line's twosel and pbon_sel3 (C2-4) and the boot time (R-XD-BOOTTIME) read from the log |
| 4 | the same H kernel as boot 2 | the same drives.txt as boot 3 | r0572_c4_h_wb13_df1.log | Workbench 1.3 with DF1's power-on NAME: board_compare.sh CAPTURE ROM ADF NAME PASS (board against host, the only check DF1 gets) |

  Two kernels for four boots (F and H; the profile comes from the card) [INF from P2-1]. One card edit, between boots 2 and 3 (add
  drives.txt). Order proposed 1, 2, 4, 3: boot 4's power-on diskette NAME is replayed on the PC after the sitting against its bytes, so
  the boot that writes (3) comes last and writes D, never NAME [CONV]. If AmigaDOS writes NAME on its own while it is mounted (a
  validation; unknown [HYPOTHESIS], no source read), board_compare.sh's medium_id check refuses the replay rather than pass falsely
  (ADR-0092 D8.4) [REPO], and the row is repeated, never silently skipped.
  Rule L is read on F images only, never on a probe image (R-DM-PROBE-L) [REPO]. The menu-open cost is read as rule L with the menu
  open (boot 1), as R0564 boot 4 did; no probe image is proposed.

9.3 Not added, unless he chooses (Question 6): a two-drive write (R-XD-PERSIST: "a sitting row that writes to two drives"). The PC proves
W1 a's logic (both drives on the fake card in one field, spec-R0571 13.7) [REPO]; the board alone gives the stop's length when two files
are first written after idle (181-333 ms if the card's, up to about twice if each file's, unsourced, ADR-0092 Context 10) [REPO]. The
row cannot ride on boot 3: there F3 must read "not connected" (the acceptance), and DF0 holds the Workbench diskette in use, which a
test must not write [REPO; INF]. It would be a fifth boot: drives.txt with `external 2`, a copy to a disposable diskette in DF1 and one
in DF2, so one more card edit and a second disposable diskette, against his four-boot choice (R5 a); it is not in the Roadmap's
acceptance [REPO].


=====================================================================================================================================
10. DESIGN SPACE (e): THE CARRIED REGISTER ROWS AND SPEC 12.9
=====================================================================================================================================

| row | what P3 does (proposed) | closes when |
|---|---|---|
| spec 12.9 / R-XD-HOTLOOP | the XD board build is the shipped F; the comparison of enter_one_cck (or its inliner) with the default build's recorded and explained in Gate 3's record; check_cck_structure.sh read; rule L at boot 1 | P3's freeze, if boot 1 holds rule L and the difference is explained |
| R-XD-MENUXD | R0571's configure refusal lifted by ADR-0086 A3 | P3's Gate 3 |
| R-XD-NOREQ | the tabs are DF1-DF3's board requester | P3's Gate 3 (host), confirmed by boot 3 |
| R-XD-CFGOFF | the shipped image reads drives.txt | P3's freeze |
| R-XD-PERSIST | his choice (Question 6): a fifth boot with two written drives, or kept open with its trigger | the row's reading, or stays open |
| R-XD-HOTPLUG | read, unchanged: the "not connected" text says to restart | his word |
| R-0070-SWAP | read, unchanged: the hash image refuses every swap on every drive; the menu shows REFUSED_HASH on every tab | its own trigger |
| R-XD-BSS | rule L at boot 1 on the larger .bss | boot 1 |
| R-XD-BOOTTIME | read from boots 3-4's logs (the power-on load of NAME) | boot 3 or 4 (information) |
| R-XD-BOOTORDER (board half) | the SD lines before the banner, the boot reaching Kickstart, on boots 1-4 | boot 1 |
| R-XD-USBXD | analysed at Gate 1; refusal or admission (8.5) | Gate 1's text, or the first image carrying both |
| R-XD-LIGHT, R-XD-BLINK | stand; the light and the blink declared in ADR-0086 A3 | his word / a source |
| R0570 C2-4 | a status-line field for twosel and pbon_sel3 under AM_EXT_DRIVES (guest.c's status line, :1299 area) | Gate 3 |
| R0570 N3-6 | the `ext-drives=on` token above CMakeLists.txt:479 | Gate 3 |
| R-DM-PROBE-L | binds: rule L on F images only | standing |
| R-DM-CUTSAME | read: a name cut on a row can hide its "(in DFk)" mark's distinction; the cut rule is unchanged | his report |

New rows proposed: R-XD-ICONCODE (the light's glyphs at 0x01-0x03; a name byte below 0x20 drawn as the substitute; trigger: a catalogue
name with such a byte, or a font change); R-XD-TABMARK (the "(in DFk)" mark compares indexes, the refusal compares identities; trigger:
a mark that disagrees with a refusal).


=====================================================================================================================================
11. THE OVERLAP WITH NATIVE USB P4, AND THE INTEGRATION ORDER
=====================================================================================================================================

11.1 Native USB P4 (not opened; NATIVE_USB_INPUT_MILESTONE_STATE.md:75): "The keyboard end to end: boot protocol, the portable units on
core 3, the virtual wire (N2 a), F12, the Caps Lock LED, hot-plug". It amends ADR-0086 at D1.1, D2.5's wording and the F12 path (Roadmap
v2.4 §9B, "Beside Native USB Input and SIMD Paths") [REPO]. P3 amends D3.2-D3.4, D5, D7, D8 and adds the light: different clauses of
the same file [INF from the two scopes]. The amendment letters follow the order of ratification: ADR-0086 ends at A2 on main, r0568-gate0
and r0571-gate0 (counted 2026-11-25) [REPO], so P3's is A3 if it is ratified first.
11.2 Code: P3 touches am_disk_menu.{c,h}, main.c (ks_menu_step, the per-drive words), am_fb_rpi4.{c,h} (the span), the font files,
am_machine.{c,h} (the light read), CMakeLists (the default, the token), guest.c (the status field); P4 is expected in kbd_input.c, the
bridge's producer, main.c's initialisation and CMakeLists [INF from its row]. Rule 3's disjointness check is made at P3's Gate 1 against
P4's declared regions if P4 has opened by then, else at P4's Gate 1 against P3's.
11.3 Rule L: the second of P3 and P4 to land reads rule L on an image carrying both (R3 a) [REPO]. If P4 is still unopened at P3's
sitting, P3's boot 1 is the reading for P3 alone and P4 owes the joint one.
11.4 Order on main: R0568 (Native USB P3, in its Gate 3) -> R0571 (P2) -> R0572 (P3), serial under rule 4 [REPO: ADR-0092 D13; P3
builds on P2 frozen]. SIMD Paths' R0561 is held and touches neither (its register row annotated by R0570) [REPO].


=====================================================================================================================================
12. THE ADR PLAN
=====================================================================================================================================

Amendments, not a new ADR [proposed]:
  - ADR-0086 Amendment A3 (the menu, HAL): D3.2 (F1-F4 = 0x50-0x53, node019B), D3.3 (the tab row, the rows per tab, the "not connected"
    page, the "(in DFk)" mark, the help row), D3.4 (the tab, the request's unit, the view per drive; the owner tags), D5.1 and D5.3 (three
    icon glyphs at 0x01-0x03 under the provenance procedure; a name byte below 0x20 drawn as the substitute; 99 glyphs), D7 (the outcomes
    per drive, REFUSED_INDRIVE, REFUSED_IDENT, REFUSED_PENDING for another drive; the drive words and `current` per drive; D7.6's single
    source of truth per drive; P2's D7.1a annotation restated as A3's text), D8 (ON with AMINDS_EXT_DRIVES; R0571's refusal lifted), and a
    new D10, the drive light (the signal, the read, the timing, the drawing; R-XD-LIGHT, R-XD-BLINK). Reason for an amendment: the tabs
    and the light are the menu's, and ADR-0086 is the menu's record (ADR-0092 put the menu's rows in "ADR-0086 A3"; P2-9, P2-15).
  - ADR-0091 Amendment A1 (the machine): D6.2, the light-state read entry (deferred to P3 by D6.2 itself); D3.4, the option's computed
    default ON (M1 b's "until P3") and the board-build sentence 12.9 discharged. Reason: ADR-0091 is the machine's and the option's
    record; ADR-0092 D9 already annotates D3.4 for P2.
  - Annotations: ADR-0092 D7.5/D10.3 (the refusal lifted), D9.3 (12.9 discharged), R-XD-CFGOFF; ADR-0071 D5 (the new outcomes are
    refusals before the eject, the swap itself unchanged); ADR-0068 A1's observation rows (the new [driver] words and the light read in
    ks_menu_step); ADR-0082 / ADR-0084 D8.5 (one more shipped default, the computed-default form); check_cores_default.sh's pins.
  - No Manifest change (G1 a stands), no Roadmap change, no ADR-0034 or packet-contract change (no input change).
  Gate 1 drafts both amendments for a blind Gate 2 (the milestone's standing constraint: "each amendment ... put to a blind Gate 2, and
  ratified by him before code") [REPO].


=====================================================================================================================================
13. THE MODEL DECISION FOR GATES 1-5 (rule 10: once, here)
=====================================================================================================================================

Decision: SONNET for Gates 1 to 5, by rule 11; the blind Gate 2 run as a fresh Sonnet reviewer that has not seen the drafts' history.
Reason: rule 13 escalates ONLY when Gate 0 finds genuinely new architecture or new CPU state. This record finds none: the tabs extend
ADR-0086's ratified hand-off model (same groups, same owner-tag rule, same take) to four drives; the light is one read-only machine entry
that ADR-0091 D6.2 already planned, plus [driver] words and three glyphs under the ratified font procedure; the per-drive swap, the
one-image rule, the boot order and the profile choice are P2's, reviewed on Opus; the machine state the switch ships is P1's, reviewed
on Opus. The switch's risk is real (rule L on a changed code shape, 8.4) but it is a risk read by the board, not new architecture.
The one named escalation (rule 13's second bullet, read with rule 10's Gate 4 exception): if 12.9's comparison, check_cck_structure.sh or
boot 1's rule L produces a finding that pattern-matching against R0563's D-A3.8 and R0565's D-A3.1 cannot explain, that finding alone
goes to the gate-deep-investigation subagent, the reason recorded. Gate 0 itself ran on Opus 5.5: a recorded rule-14 deviation (header).
If the coordinating session judges otherwise (P1 and P2 escalated on their own findings), the change is its to record; this record's
finding is stated above so that it can be checked.


=====================================================================================================================================
14. QUESTIONS FOR HIM (docs/gate0/domande.md, in Italian)
=====================================================================================================================================

Q1 the tab row's look (6.1); Q2 the blink's rhythm and whether the help row declares it (7.3; R0570 I2, I3); Q3 which tab F12 opens on
(6.3); Q4 the "(in DFk)" mark (6.4); Q5 when the icon is approved (7.4; ADR-0086 D5.3 (1) says "at the sitting"); Q6 R-XD-PERSIST's row
(9.3); Q7 the OFF build after P3 (8.2).
Not asked: what his answers settle (section 2, last paragraph); the model (section 13, the session's decision, as at P1 and P2); the
ADR form (section 12, Gate 1's draft and his ratification); R-XD-USBXD (Gate 1's analysis, then his ratification).


=====================================================================================================================================
15. THE PROPOSED STATE-FILE ROW (for the coordinating session to place; this release does not edit the state files on main)
=====================================================================================================================================

| P3 | **R0572** | The F1-F4 tabs, the drive lights, the shipped image switched, the one sitting (four boots) and the acceptance (ADR-0086 Amendment A3; ADR-0091 Amendment A1, the light read and the default; the light's glyphs drawn by the project and approved by him) | **Gate 0 DONE 2026-11-25** (branch `r0572-gate0`, from `main` `f7e2a83e`; `releases/R0572_External_Drives_Menu/docs/gate0_research.md`): F1-F4 already reach the menu and are ignored there (am_disk_menu.c:185), so no input change; the light = the motor latch plus the drive's own last written word, read once a field with the menu open through a new machine entry (ADR-0091 D6.2); the switch ON in F and H (computed default, as the menu's); two kernels for the four boots; builds on R0571's ratified text (Gate 3 after R0571's freeze-merge). Model: Sonnet at Gates 1-5 (rule 11: no new architecture found), Gate 0 on Opus a recorded deviation. Next: his answers Q1-Q7 (`docs/gate0/domande.md`), then the Gate 1 drafts for a blind Gate 2. |


=====================================================================================================================================
16. NOT DONE, AND GAPS (unsourced, stated)
=====================================================================================================================================

  - No build, no host run, no board step. Every figure is cited or arithmetic on cited figures; the board cost of the switch is unmeasured.
  - Unsourced: the A500 case LED's wiring and the light's colour (G0-R0570 3.3); the latched-per-external-drive light [INF]; the blink
    (an addition); whether AmigaDOS writes a mounted diskette it was not asked to write (9.2, [HYPOTHESIS]); whether f_readdir can return a
    name with a byte below 0x20 (4.4); the long first-commit stop's owner (card or file; ADR-0092 Context 10).
  - The check_cck_structure verdict on P3's F image (expected DIFFERS) is a hypothesis until Gate 3 runs it.
  - R0571's Gate 3 may still correct P2's text by dated notes; P3's Gate 1 follows them (3.2).
  - The ADR-0086 amendment letter (A3) assumes P3 is ratified before Native USB P4's amendment (11.1).
