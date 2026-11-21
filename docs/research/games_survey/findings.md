GAMES SURVEY - every ADF in "/home/francesco/Aminds game/" run on the host
===========================================================================
Research (Roadmap section 6): no Gates, no Freeze, may be discarded. No src/ or reference/ change.
Date: 2026-11-21. Branch research-games-survey, from origin/main 821139e1.
Asked by Francesco: "prova ad avviare tutti i giochi che ci sono nella cartella Aminds game", then
"non riesci ad arrivare al gioco vero e proprio?", "si prova anche con il pulsante sinistro del mouse",
"devi valutare che in alcuni casi come in Pang, potresti non arrivare alle schermate di gioco e devi
capire qual e' il motivo e proporre una soluzione", and a per-title table Intro / Schermata gioco
(OK / KO / da definire), which is at the top of sommario.md.


0. HEADLINE
-----------
* 74 runs: the Perceptual Oracle (machine against the Frozen Reference, epsilon = 0, frames and audio)
  PASSED on all 65 unmodified runs (no input and scripted input, 1,500-12,000 fields) and on all 8 runs
  where the same scratch fix was compiled into BOTH the machine and the Reference (Pang over 9,000
  fields included). The one FAIL is the fix in the machine against the unfixed Reference, as it must.
  No FATAL, no ERROR line anywhere.
* Gameplay reached on the host for 8 of the 16 games: Xenon, Bomb Jack, Bubble Bobble, Altered Beast,
  Double Dragon (joystick only), Giana Sisters, Turrican, Samurai (title and character choice); Pang
  too once bug A is fixed. Two demos run by themselves.
* TWO MODEL BUGS, both common to the machine AND the Frozen Reference (so the Oracle cannot see them):
  A) the disk controller's WORDSYNC gate is opened by a sync word seen while disk DMA is OFF -> Pang
     loads a truncated program and crashes (4.1). Proven by a one-line scratch fix: Pang plays.
  B) the CIA serial OUTPUT mode is not implemented (deferred by design, am_cia.c SDR write) -> games
     that acknowledge a key by shifting a byte out of SDR and waiting for the SP interrupt hang on the
     first key press: Double Dragon and Shinobi (4.3). Double Dragon without keys reaches gameplay.
* Double Dragon II: the ADF is incomplete (file "z" is 0 bytes); the CPU's unpacking is byte-identical
  to an independent re-implementation (4.2). Not a model fault.
* Second disks asked for: Fire and Ice (data disk), Lionheart (disk B), Last Ninja 3 (disk 2); the
  exporter's scripted "disk insert" was used for all three.
* Not yet explained: Toki (Guru 0000000B after loading, with or without keys, fix A does not help),
  Shinobi without keys (black after the title), Arkanoid (dark screen after start), Lionheart's
  garbled trainer text, Last Ninja 3's very slow disk-2 load, Fire and Ice after the data disk (4.4).


1. METHOD
---------
Machine: main's new machine on the host, the Kickstart 1.3 configuration the board ships (A500 PAL,
512 KB chip + 512 KB slow RAM), disk in DF0. Tools: the release tools of recent releases, built once from
origin/main (Release build, CMakeLists.txt targets refexport, refexport_new, oracle):
  refexport      = the Frozen Reference exporter      (rows, audio, F lines)
  refexport_new  = the machine exporter, serial schedule (the same machine code the board runs; the board
                   adds the cores schedule, which R0541-R0546 proved equal to the serial one)
  oracle frames / oracle audio = the Perceptual Oracle at epsilon = 0
Invocation, as R0557's oracle_r0557.sh and R0563's run3.sh do it:
  <exporter> --rom KS1.3 --adf <ADF read in place> --fields N [--script S] --rows R --audio A --out M
  oracle frames --ref R_ref --new R_new ; oracle audio --ref A_ref --new A_new --manifest M_ref
Scripted input: refexport's --script (R0508 format, used by R0521/R0522's board compare): lines
  "FIELD key make|break HEX", "FIELD mouse dx|dy N", "FIELD mouse btn BITS" (bit0 left, bit1 right),
  "FIELD joy sw BITS" (bit0 up, 1 down, 2 left, 3 right, 4 fire), "FIELD disk insert PATH".
  The pointing model puts the mouse on game port 1 (JOY0DAT, PRA bit 6) and the joystick on game port 2
  (JOY1DAT, PRA bit 7), am_pointing_model.h:64-76. The same script drives both exporters, so the Oracle
  runs with the input as part of the deterministic record.
Observation: a scratch "probe" build of the machine exporter (tools/probe_refexport.diff.txt; machine
  code untouched, read-only taps): per field the PC range sampled at every line, SR, SSP, drive motor
  lines, cylinder, side, step count; per field the count of 68000 reads of CIA-A PRA/SDR/ICR, JOY0DAT,
  JOY1DAT, POTGOR, INTREQR (through the bus trace, am_bus_trace_attach, R0396) and the port/keyboard
  model state; optional per-line registers, a cycle-level trace window, a memory dump at a field, and a
  watch of chosen instruction-fetch addresses. Its F lines equal refexport_new's on every run (checked),
  and the Oracle was always run on its rows, so the taps change nothing.
Frames: one picture every 5 s (no input) or every 1 s (with input), kept as small PNGs under
  /home/francesco/aminds-build/games-survey/runs*/<title>/frames/ (scratch, never committed), and
  contact sheets in /home/francesco/aminds-build/games-survey/sheets/. I looked at them myself.
Pass 1: 9,000 fields (180 s), no input. Pass 2: the start sequence from the moment the title/intro is
  up (T): joystick port 2 FIRE, then LEFT MOUSE BUTTON, SPACE, RETURN, F1, "1", joystick DOWN, FIRE,
  FIRE, one every 4 s (presses held 6-10 fields), then 60 s of play (left/right/up/down with fire,
  a left mouse click every 10 s). Generator: tools/gen_input.py.txt.
Host cost: refexport_new's --profile, host seconds per emulated second on THIS PC (one thread, serial
  schedule, nice 19, 1-3 runs in parallel beside another agent's builds - noisy, indicative only).
  It is NOT a board figure; nothing here reads board load.


2. TABLE (main's machine; "fix A" = the scratch WORDSYNC experiment; times are emulated)
--------
title (disk)          | intro / title                    | gameplay (how, or why not)                       | Oracle eps=0       | host %RT
----------------------+----------------------------------+--------------------------------------------------+--------------------+---------
Xenon                 | OK: logo 15 s, attract by 35 s   | OK: port-2 FIRE on "GAME OVER/PRESS FIRE" (43 s);| PASS (2 runs)      | 25-34
                      |                                  | ship, pilot portrait, moves with the script      |                    |
Bomb Jack             | OK: CLI, blue screen + pointer   | OK: LEFT CLICK (24 s) -> title; FIRE (52 s) ->   | PASS (2)           | 22-41
                      | (waits for a click)              | "PLAYER 1", score 220..880, lives lost           |                    |
Bubble Bobble         | OK: title 25 s, hiscore attract  | OK: key "1" (50 s): story, ROUND 01, score 1090  | PASS (2)           | 25
Altered Beast (1)     | OK: Avenger trainer menu         | OK: MOUSE down onto "Start Game" + left click:   | PASS (3)           | 25-38
                      |                                  | title (Activision/Sega), level 1, HUD; the menu  |                    |
                      |                                  | never reads JOY1DAT (joystick/keys do nothing)   |                    |
Double Dragon         | OK: Hackerlight intro            | OK with JOYSTICK ONLY: fire -> title "PRESS 1 OR | PASS (4)           | 30
                      |                                  | 2", garage stage, TIME 97->84. KO with any key:  |                    |
                      |                                  | hangs in its keyboard handler (bug B, 4.3)       |                    |
Giana Sisters         | OK: Red Sector, Time Warp screen | OK: joystick LEFT/RIGHT on "LEFT FOR ONE AND     | PASS (4)           | 40
                      | title "THE ..." + attract demo   | RIGHT FOR TWO PLAYER": GIANA then MARIA play     |                    |
Turrican              | OK: Tristar intro, decrunch, art | OK: fire; level 1 (tile reveal, rocks), lives    | PASS (3)           | 46-50
                      | title picture (92 s)             | 03->01, TIME counting                            |                    |
Pang                  | OK: Horizon intro (LEFT CLICK),  | KO on main: crash 5 s after the start (bug A,    | PASS on main (16); | 18-31
                      | Ocean logo, credits              | 4.1). OK with fix A: city map, stage 2-4         | PASS fix-vs-fix    |
                      |                                  | MT.KEIRIN, lives 6->0                            | (9,000 fields)     |
Samurai               | OK: LSD intro (LEFT CLICK), CLI  | OK (partial): key "5: START" in the options box: | PASS (3)           | 44
                      | doc text, options box            | title, character-choice book. Keys typed at the  |                    |
                      |                                  | CLI pause its console (AmigaDOS), not a fault    |                    |
Fire and Ice (1)      | OK: crack intro (LEFT CLICK),    | da definire: "DISK REQUEST - put your data disk  | PASS (4)           | 25
                      | Graftgold, Cool Coyote title     | in DF0: and press space or fire"; with disk 2    |                    |
                      |                                  | inserted + fire it loads a map strip, empty play |                    |
                      |                                  | area until 180 s                                 |                    |
Lionheart (A)         | da definire: trainer text screen | da definire: Thalion "loading - please wait",    | PASS (4)           | 40-58
                      | with GARBAGE glyphs (also with   | intro picture, disk icon "2" = asks for disk B;  |                    |
                      | fix A); waits for a mouse button | with B: OPTIONS menu works (joystick), the       |                    |
                      |                                  | script did not reach "start"                     |                    |
Last Ninja 3 (1)      | OK: System 3 logo, credits,      | da definire: fire skips to the HIGH SCORE TABLE; | PASS (4)           | 35
                      | ninja picture                    | then "PLEASE INSERT DISK 2"; with disk 2 it      |                    |
                      |                                  | loads ~1 cylinder every 4 s on a black screen    |                    |
                      |                                  | and stays black (same with fix A)                |                    |
Shinobi               | OK: Paranoimia intro, Sales Curve| KO: with keys, hangs in its keyboard handler     | PASS (5)           | 60
                      | title (ninja face)               | (bug B); joystick only: black after the title,   |                    |
                      |                                  | PC $402A-$40C0 at IPL 7 (cause not found; same   |                    |
                      |                                  | with fix A)                                      |                    |
Toki                  | OK: Corsair intro, Defjam trainer| KO: after the Ocean credits Guru #0000000B       | PASS (5)           | 56
                      | (F1 toggles, LEFT CLICK starts)  | (line-F) .00C01570, then reboot - with keys,     |                    |
                      |                                  | without keys and with fix A (cause not found)    |                    |
Arkanoid (compilation)| OK: CLI menu, "a"+RETURN, brick  | KO / da definire: after the start a dark blue    | PASS (4)           | 26-45
                      | intro, Taito title               | screen, motor on at cyl 52 (same with fix A)     |                    |
Double Dragon II      | KO: CLI "Unable to load z: Error | KO: bad ADF (4.2); typing "dragon" runs it ->    | PASS (3)           | 26-40
                      | code 121"                        | JMP $7F000 into empty memory -> Guru 0000000B    |                    |
Pegasus (demo)        | OK: "Loading Pegasus!", demo     | n/a                                              | PASS               | 44
tek-crapbox-25 (demo) | OK: menu picture, scroller       | n/a                                              | PASS               | 62-75

All 20 first disks boot (drive runs; the insert-disk picture is never shown).


3. IS THE INPUT DELIVERED? (Francesco's question 1-3)
-----------------------------------------------------
Yes, on every traced title. Evidence (probe R lines, per field, reads by the 68000):
* Pang, Horizon intro: 1 read of CIA-A PRA per field; the left click at field 1000 drops PRA bit 6
  (port_a_input $BF -> $9F) and the intro ends at the next field. At the Ocean logo the game reads PRA
  about 2,200 times a field (a tight fire-button loop); the port-2 fire at field 2200 drops bit 7 and
  the loop exits the same field. Both buttons start it; SPACE does not (not read).
* Xenon: PRA and INTREQR every field; the fire at field 750 is seen (bit 7 low) but ignored while the
  game is still loading (until t = 32 s); the fire at field 2150, on "PRESS FIRE TO START", starts it.
* Altered Beast's trainer menu: PRA 1,900-2,900 times a field, JOY0DAT and POTGOR every second field,
  never JOY1DAT; the port-2 fire is delivered (PRA bit 7 low at field 501) but the menu ignores it;
  the joystick DOWN reaches JOY1DAT's pins (joypins $EF, counter 01) but nobody reads JOY1DAT.
  The keyboard: SPACE at field 900 is handshaken (SDR and ICR read, CRA written) - delivered.
* Timing (question 2): the early presses fall into loading on Xenon and Bubble Bobble (harmless, the
  later presses start them); presses of 6-10 fields were always long enough.
* Mapping (question 3): mouse = port 1 (JOY0DAT, PRA bit 6, POTGOR for the right button), joystick =
  port 2 (JOY1DAT, PRA bit 7) - as on the A500. A joystick in PORT 1 cannot be scripted (the port is
  fixed by AM_PTR_PORT); none of the traced games needed it.


4. WHY SOME TITLES DO NOT REACH GAMEPLAY - CAUSES AND PROPOSED SOLUTIONS
------------------------------------------------------------------------
4.1 PANG - MODEL BUG: the WORDSYNC gate latches a sync seen while disk DMA is off
  Symptom (deterministic, same field with fire, mouse, or no input at all): after the start input the
  game seeks cylinder 0 -> 33 side 1, reads, unpacks for ~3 s, then at field 2452 (fire at 2200)
  executes garbage at $10000: a MOVEA loads SSP with $E2F50001 (odd, nonexistent) and the next word is
  an illegal instruction; the exception cannot stack on an odd SSP, so the model re-enters the
  Kickstart's default stub $FC081A (vector 3, address error) without end, SSP running down ~$9AE0 a
  field; later PC = $220005. Black picture, motor off. (A real 68000 would HALT on that double fault;
  the model keeps re-entering - a secondary deviation, row it separately.)
  Chain of evidence:
  a) The loader (at $0B14-$0D04, a standard 11-sector MFM reader) asks for 6,400 words at $7C000 with
     DSKLEN $9900 twice, ADKCON WORDSYNC|MFMPREC|FAST, DSKSYNC $4489, after writing DSKLEN $4000 and
     waiting ~92 ms on CIA-B timer A with the motor on. It then searches the buffer for the sector it
     needs and checks its data checksum.
  b) The buffer the model filled (dump of $7C000 at field 2269, tools/mfmcheck.py.txt): it does NOT
     begin at a sync word. Word 0 is 94 words inside sector 8's data; the first sync is at word 450
     (sector 9); sectors 9, 10, 0..7 follow, all with good checksums and data equal to the ADF; sector
     8's header is at word 6240 and its data runs past the end of the 6,400-word buffer.
  c) The loader's own trace (watch of its branch targets): sector 7 found and copied; sector 8 found
     at the buffer end, data checksum MISMATCH (BNE.W at $0C3E taken to the retry at $0B8C); the
     retry reads 8, 9, 10, then looks for an 11th sector of the track, does not find it within 11
     headers and gives up (BRA at $0C0E). Only 4 sectors (2 KB) of the 113,375-byte packed file
     ("Ice!" header at $10000, unpacked size $44848) are loaded; the unpacker runs on the rest of
     memory and writes garbage.
  d) The cause in the model: am_chipset.c's word-feed sets dsk_synced at EVERY sync match, "whatever
     WORDSYNC says" and whether the controller is armed or not (am_chipset.c:3293-3313); dsk_synced is
     cleared on a disarming DSKLEN write and at completion, and deliberately NOT on the arming write
     (am_chipset.c:2027-2033). So the $4000 write clears it, a sync word passing under the head during
     the 92 ms wait sets it again, and when the DMA starts the gate is already open: the first word
     transferred is whatever is under the head. AHRM node0195 (as quoted at am_chipset.c:3201-3208):
     "no data is transferred until a word is found in the input stream that matches the word in the
     DSKSYNC register" and "On read, DMA will start with the following word from the disk" - the match
     has to happen after the DMA is started. Hypothesis-grade cross-check, WinUAE at the project's pin
     975a167c (disk.cpp, read 2026-11-21): DSKLEN's start block (both writes with bit 15) calls
     DISK_start(), which does "dma_enable = (adkcon & 0x400) ? 0 : 1;" - the sync wait is RE-ARMED at
     every start with WORDSYNC set - and wordsync_detected() sets "dma_enable = 1" on the match.
  e) Experiment (scratch only, tools/wordsync_experiment.diff.txt, one line): latch dsk_synced only
     while dsk_active. Pang then loads cylinders 33-44, 53-64 and 1-7, shows the city map ("CHOOSE THE
     CITY TO START") and plays stage 2-4 MT.KEIRIN (TIME 103, the player and a big ball) - gameplay.
     The Oracle against the unpatched Reference fails, as it must, from field 2253 (audio first). With
     the same one-line fix compiled into the Reference too (patch/refexport_patched), the Oracle PASSES
     over 9,000 fields of Pang with the scripted input, frames and audio: city map, stage 2-4, lives
     6 -> 0, the attract again.
  Proposed solution: a release that corrects the Reference and the machine (ADR-0031 amendment):
  the WORDSYNC gate opens only on a match seen while the controller is armed and running (or, the
  same in effect, is cleared by the starting DSKLEN write); DSKSYN in INTREQ stays independent, as
  node0195 says. Acceptance: Pang to gameplay; the acceptance set's golden F lines (a change there
  would be a finding); every title of this survey re-run. With the fix in both,
  Lionheart, Fire and Ice, Giana Sisters, Toki, Arkanoid, Shinobi and Last Ninja 3 were re-run: no change
  in what they show (and the Oracle fix-vs-fix PASSES on all), so only Pang is known to need it.
  Secondary row: double bus/address fault during exception stacking should HALT the 68000 (MC68000
  PRM), not loop; it only changes what a crash looks like.

4.2 DOUBLE DRAGON II - BAD ADF, not the model
  The startup-sequence runs "z", which is a 0-byte file on this disk (AmigaDOS error 121, "file is not
  executable"), then stops at the CLI prompt. Typing "dragon" RETURN runs the game file: it takes over
  the machine (privilege trick through vector 8), relocates to $10000, unpacks 82,811 bytes to
  $1C200-$3057B with a ByteKiller-style routine (LSR/ROXL/ROXR/MOVE to CCR), then JMP $7F000. $7F000
  holds zeros, the CPU slides through empty memory and Kickstart shows Guru Meditation #0000000B.00C05128.
  Evidence the CPU is right: the same routine re-implemented in Python instruction by instruction
  (tools/bk_decrunch.py.txt) consumes the packed data exactly and its 82,811 bytes are byte-identical
  to the emulated RAM. Nothing in "dragon" writes $7F000: the missing "z" presumably did.
  Solution: another dump of the disk (a complete "z"). Not a model fix.

4.3 DOUBLE DRAGON, SHINOBI - MODEL GAP: CIA serial OUTPUT mode (bug B)
  Symptom: the first scripted key (SPACE) hangs the game with a black screen; the CPU sits in a level-2
  interrupt (SR $220D) polling CIA-A ICR ~775-3,260 times a field.
  Evidence (memory dump + per-line registers at field 3000):
    Double Dragon, its keyboard handler at $76786: tests ICR bit 3 (SP), reads SDR, writes CRA = $57
    (START, PBON, OUTMODE, LOAD, SPMODE=1 = serial OUTPUT), writes SDR = 0 (starts shifting a byte out
    as the key acknowledge), then "BTST #3,$BFED01 / BEQ" at $767BA-$767C2 waiting for the SP interrupt
    that signals the end of the transmission. Shinobi does the same at $5E3C-$5E44.
  Cause in the model: am_cia.c, the SDR write: "OUTPUT mode stays deferred, because it needs Timer A
    as a baud generator and drives CNT as an output (node0140) - a separate mechanism with no consumer
    yet. A guest write to SDR therefore still only stores." So the SP interrupt never comes. The
    Kickstart's own keyboard handshake does not wait for SP, which is why the OS titles were not hit.
  Confirmation: Double Dragon with joystick and mouse only (no key events) reaches gameplay.
  Proposed solution: a release that implements CIA serial output (node0140/0141/0147: SPMODE=1 shifts
    SDR out on CNT at half the Timer A underflow rate, 8 bits, then SP in ICR), in the Reference and the
    machine (ADR-0022 amendment). It now has its consumers: these two games. Until then, a board sitting
    with these titles must not touch the keyboard.

4.4 NOT YET EXPLAINED (symptoms recorded for a later release)
  * Toki: after the trainer (LEFT CLICK) the game loads, shows the Ocean credits, then at field ~4326
    the PC slides linearly through empty memory from $0F4404 (SSP $0002FC) and Kickstart shows
    Guru #0000000B.00C01570, then reboots. Same with keys, without keys, and with fix A.
  * Shinobi (no keys): title at 30 s, loads to cylinder 0 side 1, black screen, PC $402A-$40C0 with
    SR $2714, motor ~40 % of the time. Same with fix A.
  * Arkanoid: the game starts (title gone) into a dark blue screen (one colour, $001), motor always on
    at cylinder 52 side 1, PC $0E7E-$839A, keyboard handshake running (SDR read, CRA writes). Same with
    fix A.
  * Lionheart: the crack's trainer text screen shows garbage glyphs (hires text, unchanged with fix A);
    the rest (Thalion logo, intro picture, disk B request, OPTIONS menu) looks right.
  * Last Ninja 3, disk 2: ~1 cylinder every 4 s (55->73 in 80 s) on a black screen, then idle at PC
    $2C00C-$2C060, IPL 7, black. Same with fix A.
  * Fire and Ice, data disk: after the insert and FIRE the map strip loads at the bottom, the play
    area stays empty (red/blue) until 180 s; perhaps more input is needed.

4.5 SCRIPT, NOT MODEL
  * Altered Beast's trainer menu is mouse-driven (reads PRA ~2-3 thousand times a field, JOY0DAT and
    POTGOR, never JOY1DAT): mouse down + left click starts it.
  * Samurai: keys typed while the startup-sequence echoes text pause the AmigaDOS console, so the
    script never reaches "samurai.ami"; with the mouse only, then key "5", it starts.
  * Many crack intros wait for the LEFT mouse button (Pang, Bomb Jack, Fire and Ice, Toki, Samurai).


5. HOST COST (this PC, indicative)
----------------------------------
refexport_new, serial schedule, host time / emulated time: 18-75 %, noisy (1-3 runs in parallel beside
another agent's verify). The heaviest: tek-crapbox-25's menu (62-75 %), Shinobi (60 %), Toki (56 %),
Turrican (46-50 %), Samurai and Pegasus (44 %). The gameplay screens reached run at 25-50 %. No per-line
board counter exists on the host; board load is not estimated here.


6. BEST CANDIDATES FOR THE FIRST BOARD SITTING
-----------------------------------------------
Gameplay on the host with the Oracle exact: Xenon (port-2 fire), Bubble Bobble (key "1"), Bomb Jack
(left click, then fire), Turrican (fire), Giana Sisters (joystick left/right), Altered Beast (mouse in
the trainer menu); Double Dragon with the joystick only. Pegasus and tek-crapbox-25 run by themselves.
Pang after release A; Shinobi after release B; Double Dragon II needs a good ADF.


7. FILES
--------
Scratch (never committed): /home/francesco/aminds-build/games-survey/ - runs/ (no input), runs2/
(scripted input, diagnostics, fix experiments), sheets/ (contact sheets), inputs/ (scripts), patch/
(the scratch fix, built into probe_patched and refexport_patched), queue2.txt.
Committed here: tools/ (the probe diff, the fix diff, the drivers and helpers, as .txt).
