R0565 GATE 0 - TASK 1: EVERY TITLE THE SURVEY LEFT UNEXPLAINED, TRACED TO A CAUSE
2026-11-21. Host only, no board. Opus 5.5 (Gate 0 agent; rule 14 deviation recorded in the Release Document).
Input: the games survey (branch research-games-survey, docs/research/games_survey/findings.md, sommario.md).
Labels: [established] = seen in the run's own registers, memory or bus trace, or quoted from a source;
[inferred]; [hypothesis-grade] = WinUAE/vAmiga source (pinned commits, ADR-0060 terms); [unknown].
No ROM or ADF bytes and no ADF-derived pixels are committed: code is quoted as disassembly at stated
addresses of the RUNNING machine's memory, frames are described in words.

=====================================================================================================
0. METHOD AND INPUTS
=====================================================================================================
- The machine: main's new machine (origin/main 4af65095; src/ and reference/ identical to 821139e1,
  the survey's base), Kickstart 1.3 (sha256 ee05862d...c113ca53), A500 PAL, 512 KB chip + 512 KB slow,
  disk in DF0. ADFs read in place from "/home/francesco/Aminds game/" (sha256 in section 9).
- The probe: the survey's read-only probe build of refexport_new (its F lines equal refexport_new's),
  extended twice in scratch (tools/probe_v6_v7.diff.txt): v6 counts, per field, every 68000/DMA bus
  cycle outside the decoded windows (chip $000000-$07FFFF, slow $C00000-$C7FFFF, CIA, custom, ROM),
  split into "chip mirror range" $080000-$1FFFFF and "other"; v7 also prints every bus write to
  VPOSW/VHPOSW ($DFF02A/$DFF02C). Per-line registers (AMLINES), memory dumps (AMDUMP), bus-cycle
  traces (AMTRACE) and instruction-fetch watches (AMWATCH) as in the survey.
- Disassembly: m68k-linux-gnu-objdump (binutils, -m m68k:68000) on dumps of the running memory.
- Experiments: one scratch change at a time, compiled into BOTH the machine and the Frozen Reference
  (scratch copies of the files, never in the repository; tools/scratch_patches.txt). Every experiment
  that changes the machine was run through the Perceptual Oracle against the equally patched Reference.
- Runners: tools/diag.sh.txt (probe only), tools/orun.sh.txt (machine, Reference, Oracle),
  tools/build_variant.sh.txt (a scratch variant of both trees).

=====================================================================================================
1. TOKI - MODEL BUG C: CHIP RAM IS NOT MIRRORED ABOVE $07FFFF (convention H-M2)
=====================================================================================================
SYMPTOM (survey): after the Ocean credits the PC slides through empty memory from $0F4404 and
Kickstart shows Guru #0000000B, with or without keys, with or without fix A.
EVIDENCE [established]:
- The unmapped-access counter: field 3754, one write at $080000; field 4326, 9,221 accesses starting
  with a WRITE at $0F0000; every later field, 35,412 reads sliding upward from $0F4406. No other
  title of the survey's unexplained set touches the $080000-$1FFFFF range after the Kickstart boot.
- Per-line registers, field 4326: PC in a MOVE.L (A1)+,(A0)+ / DBF loop at $000340-$000342 with A0
  running $0F0020..$0F03F4 (lines 217-234); line 235 PC $02A12A, SSP $000300; line 236 PC $0F00A0.
- The code at $000300 (dump at field 4327; it is the crack's trainer, installed by the Defjam intro):
    $31E  MOVE.W #$4EF9,$2B72E          ; patches the game: JMP abs.l ...
    $326  MOVE.L #$000F0000,$2B730      ; ... $000F0000
    $330  LEA (pc),A0 / MOVEA.L (A0),A0  ; A0 = $000F0000
    $336  LEA $235C0,A1 / MOVE.W #$100,D0
    $340  MOVE.L (A1)+,(A0)+ / DBF D0    ; copies 257 longs to $0F0000
    $346  JMP $23800                     ; starts the game
  The bus trace of field 4326, line 235: instruction fetches at $02B72E/$02B730/$02B732 (the patched
  JMP), then fetches at $0F0000, $0F0002, ... - the machine executes the patch target, which reads
  $0000 everywhere because the model drops writes and returns $0000 above $07FFFF (ADR-0016 D1:
  "$080000-$0FFFFF ... deliberately left undecoded in the A500 reference config"; H-M2 "no mirrors are
  modelled", CORRECTNESS_CAMPAIGN_STATE.md:394). $0000 is ORI.B #0,D0: the PC slides to the end of
  the 24-bit space and Kickstart's exception stub ends in the Guru.
- On an A500 with an OCS (8370/8371) Agnus and 512 KB of chip RAM, $0F0000 is $070000 seen through the
  chip RAM's address decode (section 2 of t2_sources.md for what the sources do and do not say). The
  trainer's routine at $0F0000 then runs from $070000.
EXPERIMENT (variant C, scratch): CPU accesses at $080000-$1FFFFF resolve to chip RAM at (address AND
$7FFFF), timing class ARBITRATED, in both trees. Toki, the survey's no-key script, 9,000 fields: the
Ocean credits, the map "1: LABYRINTH OF CAVES" with its story text, then stage 1 played (the ape on
screen, the HUD with STAGE 1, TIME, TOP 00001500). Oracle machine-vs-Reference (both with C): frames
PASS, audio PASS, F lines EQUAL (9,000). [The HUD's TIME stays at 4:31 in the frames looked at, which
is consistent with the trainer's infinite-time option; not judged.]
CLASSIFICATION: MODEL BUG (convention H-M2, ADR-0016 D1's undecoded window), fixed by C.

=====================================================================================================
2. SHINOBI (WITHOUT KEYS) - TWO MODEL BUGS: E (ADDRESS-ERROR STACKED PC) AND G (NON-INTERLACED FIELD)
=====================================================================================================
SYMPTOM (survey): title at 30 s, loads cylinder 0 side 1, black, PC $402A-$40C0, SR $2714, motor
about 40 % of the time. (With keys it first hangs in the keyboard handler: bug B, section 7.)
2a. THE ADDRESS ERROR [established]:
- $F8DC: LEA $15B3A,A0 / MOVE.L A0,$0C          ; vector 3 (address error) := $15B3A
  $F9AE: JSR $410C
  $F9B4: TST.L $0001.W                           ; a deliberate odd-address read -> address error
  $F9B8: TST.B D1 / BEQ $F9B8
- The handler at $15B3A: BSR $15B48 (saves registers, motor on, DSKLEN $0001 twice, seeks track 1,
  BSR $15B94 - which the crack replaced by "MOVE.L #$3280,D0; RTS" in place of the original
  track-length measurement that follows it at $15B9C - CMP.W #$3260,D0; SCC D1; motor off; restores
  every register but D1), then TST.B D1 / BEQ fail / ADDQ.L #8,SP / RTE. The ADDQ drops the group-0
  frame's access address, IR and status word, and RTE returns through the stacked SR and PC.
- Per-line registers, field 3000: the PC visits $F9B4, $15B3A-$15B92 and the drive routines at
  $4042-$40C4 in a cycle, every field: RTE returns to $F9B4 itself, TST.L $0001.W faults again, and so
  on forever. The model stacks the faulting instruction's own address: am_cpu_raise_address_error
  pushes cpu->pc, which "handlers never advance ... before their accesses succeed" (ADR-0011 :105).
- MC68000 UM 6.3.9.1 (p.6-16) / 6.3.10: "The value saved for the program counter is advanced 2-10
  bytes beyond the address of the first word of the instruction that made the reference causing the
  bus error" - and the address error stacks "the same ... information". The model's value is advanced
  0 bytes: outside the documented range.
EXPERIMENT (variant E, scratch): a data-access address error stacks cpu->pc + 4 (for this instruction,
the address after its extension word; both emulators give exactly this value, t2 section 5). Shinobi,
joystick script: the protection passes, the game loads, MISSION ONE, stage 1 is played (timer 2:57,
2:52) - and at field 4328 the game freezes on the same picture (timer 2:51, a NOP loop at $131BC that
exits only on game variables). Oracle (both with E), 5,750 fields: frames PASS, audio PASS, F EQUAL.
2b. THE SECOND PROTECTION [established]:
- $FE00: MOVE.L $4E8C,D0 / EOR.L ($53D8),D0 -> D0 = $00DFF004 (VPOSR) ; MOVEA.L D0,A0
  $FE0E: D1 = word($15A00) EOR word($15CC0) = $0138 (= 312)
  $FE20: MOVE.W #8,$15B10 (the scroll speed)
  $FE28: MOVE.L (A0),D0 / ANDI.L #$1FF00 / LSR.L #8 -> the 9-bit vertical beam position
         CMP.W D1,D0 / BEQ done / DBF D7 (65,536 polls)
  $FE3A: CLR.W $15B10                                  ; not found: scroll speed 0
  So the game polls the beam until it reads LINE 312 and, if it never does, sets its scroll speed to
  zero; its later loop at $131AC hangs when the timer and $15B10 are both zero.
- In the model a non-interlaced PAL field has 312 lines, 0..311 (am_timing.c:195, "a wrap that finds
  LACE clear FORCES the flop to 0 - the short field"; I-6's ratified value, ADR-0025 / ADR-0040 D1):
  line 312 never occurs, so the protection always fails. [The emulator check of the VPOSW write path
  is in section 2c.]
EXPERIMENT (variant G + E, scratch): the wrap that finds LACE clear forces the field flop to 1 (the
long field, 313 lines). Shinobi, joystick script, 7,000 fields: the stage plays on - the timer counts
down (2:56 .. 2:24), enemies, the score at 200, a life lost, the "File No. 4162 KEN OH" screen, play
again. Oracle (both with G and E): frames PASS, audio PASS, F EQUAL (7,000).
2c. WHO MAKES THE LONG FIELD ON THE REAL MACHINE [established + hypothesis-grade + open]:
- The AHRM gives: VPOSR bit 0 "Allows PAL line counts (313) to appear in PAL versions" (node015F);
  "312, then 313 lines" for the INTERLACED fields (node004D, "(interlace only)"); VPOSW "Bits same as
  VPOSR" (node015F) - the LOF bit is writable. Table 3-13's 283 displayable PAL lines (node0085) is
  what I-6 cited as corroborating a 312-line normal frame.
- vAmiga 7ae95310 starts every reset with a long frame ("Start with a long frame", Agnus.cpp:114-115)
  and so shows line 312 every non-interlaced frame; WinUAE 975a167c clears LOF at a hard reset
  (custom.cpp:14222) and shows line 312 only after a VPOSW write sets LOF (custom.cpp:7768-7770) or
  after interlace is switched off during a long field. The two disagree (t2 section 6).
- The model ignores VPOSW altogether (ADR-0025 D4: unclaimed, so a write cannot move machine time).
  The v7 probe logs exactly one VPOSW write in the first 3,000 fields of Shinobi AND of Workbench 1.3,
  at field 105, from Kickstart 1.3 itself: graphics.library at $FCAF84-$FCAF90 (decoded from the ROM)
  does "MOVE.W VPOSR,D0 / ORI.L #$8000,D0 / MOVE.W D0,VPOSW" - it SETS the long-frame bit at boot.
  With LACE clear nothing toggles it afterwards, so on the original machine every non-interlaced field
  after Kickstart's boot is LONG (313 lines) and line 312 exists. The model drops that write and also
  forces the flop to 0 at every non-interlaced wrap (C-IL3). Evidence: evidence/vposw_writes.txt.
EXPERIMENT G2 (the shape proposed, scratch, in the combined variant "all"): VPOSW bit 15 writes the
  flop; a non-interlaced wrap keeps it. Its golden effects are in t3.
CLASSIFICATION: MODEL BUG E (address-error stacked PC, primary source UM 6.3.9.1) and MODEL BUG G
(the non-interlaced field length / LOF, convention I-6, evidence class Francesco's).

=====================================================================================================
3. LAST NINJA 3 (DISK 2) - MODEL BUG F: THE 68000 TRACE EXCEPTION IS NOT MODELLED
=====================================================================================================
SYMPTOM (survey): with disk 2 the game loads "about 1 cylinder every 4 s" on a black screen, then idles
at PC $2C00C-$2C060 at IPL 7, black.
3a. THE SLOW LOAD IS THE PROGRAM'S OWN PACE [established] - not a model fault:
- The loader at $1B400-$1B7A2 (dump at field 6700) reads one whole track per call without WORDSYNC
  (ADKCON $6600 clear, then $9100/$8100: FAST and MFMPREC only; DSKLEN $9CBE = 7,358 words, written
  twice) and waits for DSKBLK by polling INTREQR (400,000 polls, $1B4FA). Between batches it turns
  the motor OFF, decrunches (the bit-stream unpacker at $1B6CA-$1B7A2), turns the motor ON again and
  spins a CPU delay of 300,000 SUBQ.L/BNE iterations ($1B540-$1B554, about 0.76 s) before polling
  /RDY.
- The instruction-fetch watch with disk 2 inserted (fields 5626-6049): every track read SUCCEEDS
  ($1B518, DSKBLK seen) 16-18 fields after it starts; the motor-on delay is 44 fields; one decrunch
  run took 112 fields (5875-5987) with the motor off. 55 -> 73 cylinders in about 90 s is these three
  numbers added up. Nothing in it waits on a model timeout.
3b. THE BLACK IDLE IS A TRACE-VECTOR DECODER THAT NEEDS THE TRACE EXCEPTION [established]:
- At field 11081 the loader reads cylinder 78 (DSKLEN $DAA8, no sync: the protection track) and jumps
  into code at $2BFC8 that is ENCRYPTED in memory (the dump at the field's first line is not valid
  68000 code from $2BFB4 on).
- The bus trace of lines 133-137: an illegal-instruction exception (vector 4 read at $10/$12) at
  $2BFE6, a MOVEM of 16 registers to the stack, a second vector-4 exception at $2BFFC, then at $2C00E
  MOVEM.L (PC),D0-A6 (15 longs of code bytes into the registers), ten MOVE.L #imm,-(SP), at $2C050
  MOVE.L SP,$24 (vector 9, TRACE := the stack), $2C056 ORI.W #$A71F,SR (T := 1), $2C05A ADDQ.L #6,$24.
- The 68000 would now take a trace exception after the ADDQ and run the decoder on the stack. The
  model takes none - "9 (Trace): no code generates it yet" (am_cpu.c:1731) - so it executes the next
  encrypted words: MOVEQ at $2C060, then $712C at $2C062, an illegal encoding (vector 4 = $2C00C),
  whose handler starts with MOVEA.L A0,A7: A7 := $D046D246 (a code long loaded by the MOVEM). From then
  on every push goes to $46D2xx (decoded as an empty autoconfig window) and the code loops at IPL 7.
- MC68000 UM 6.3.8 (p.6-15): "If the T bit is set (on) at the beginning of the execution of an
  instruction, a trace exception is generated after the instruction is completed." The model never
  generates it.
EXPERIMENT (variant F, scratch, together with E): after an instruction that began with SR.T set and
raised no exception of its own, take exception 9 (6-byte frame, the next PC). Last Ninja 3, disk 2
inserted at field 5500, 16,000 fields: the decoder runs, the game starts: the street scene with the
ninja and an enemy, the HUD (POWER, the score 000000, the hooded face), "4 LIVES LEFT", play. (Machine
only; F's Oracle run is in t3.)
CLASSIFICATION: MODEL BUG F (trace exception, primary source UM 6.3.8; a NEW CPU mechanism). The slow
loading is the program's design (not a fault).

=====================================================================================================
4. LIONHEART - MODEL BUG D: THE HIRES FETCH AT DDFSTOP $D8 IS ONE WORD SHORT
=====================================================================================================
SYMPTOM (survey): the crack's trainer text screen shows garbage glyphs (with or without fix A).
EVIDENCE [established]:
- The crack reboots through Kickstart at field 454 (the unmapped counter shows Kickstart's boot
  pattern again) and AmigaDOS loads a program to $17000-$19400. At field 866-870 it unpacks (the
  bit-stream decoder at $173C0-$174E6) and draws the text with the CPU (the loop $18254-$1829E: a
  character minus 32 indexes a font of 94 glyphs x 8 rows, $187CE; one byte per glyph row, written
  88 bytes apart; a text row is 9 x 88 = 792 bytes), then waits for a mouse button at $181B8.
- Its Copper list at $186CC: DIWSTRT $2C75, DIWSTOP $2CC9, DDFSTRT $0030, DDFSTOP $00D8, BPLCON0
  $0200 then $A200 (HIRES, two planes), BPL1MOD = BPL2MOD = 0, BPL1PT $19AC0, BPL2PT $19B18 = BPL1PT
  + 88 (the second plane is the first one line lower: a drop shadow, colours 1 = $222, 2/3 = $AAA).
- So the program's bitmap has 88-byte rows and modulo 0: it needs 44 words fetched per plane per line -
  exactly node0072's formula, "DDFSTRT = DDFSTOP - (4 * (word count - 2)) for high resolution".
  The model fetches 43 (am_chipset.c bpl_ddf_window: start $30, stop $D8, units of 4 CCK from $30 to
  $D8 inclusive = 43; "the pair's second unit would start at $DC, so it does not happen", the R0410
  "fact 4", ADR-0026 D3, and A1's rounding leaves $D8 as it is). Every line therefore starts 2 bytes
  earlier than the program laid it out, and each glyph's 8 rows are smeared sideways: the garbage.
EXPERIMENT (variant D, scratch): in hires the unit after the stop is always fetched (start $30, stop
$D8: 44 words). Lionheart: the trainer screen reads cleanly - "A.N.T.H.R.O.X", "Trained: Lionheart
FINAL +16", the cheat list, the greets - with its drop shadow.
- The AHRM, node0085: "In high resolution mode the maximum here is 49 words, because the rightmost limit
  remains ($D8) and only one word is fetched at this limit." The model's rule reproduces exactly that
  sentence (DDFSTRT $18 -> 49 words); the program needs the other count. WinUAE and vAmiga both fetch a
  whole last fetch unit at $D8 (44 words for $30-$D8, 50 for $18-$D8) and neither comments on the
  sentence (t2 section 4). A source-weighting question: t2 section 4 and the questions.
CLASSIFICATION: MODEL BUG D, against a primary sentence; evidence class Francesco's.

=====================================================================================================
5. ARKANOID (COMPILATION) - SCRIPT: THE SURVEY'S SPACE PRESS IS THE GAME'S PAUSE KEY
=====================================================================================================
SYMPTOM (survey): after the start a dark blue screen, motor on at cylinder 52, PC $0E7E-$839A.
EVIDENCE [established] (dump of chip RAM at field 5100):
- The main loop ($1240-$1272) waits for the long at $F8 to change; $F8 is incremented only by the
  routine at $2E62, which the level-3 handler ($0D70) runs only if bit 1 of $C7FD is set (or bit 3,
  a single-step request, cleared as it is used): "BTST #1,$C7FD / BNE work / BCLR #3,$C7FD / BEQ skip".
- The level-2 (keyboard) handler at $0E7E decodes the key code (NOT.B, ROR.B #1) and at $0FA4:
  "CMPI.B #$40,D0 / BNE ... / BCHG #1,$C7FD": raw key $40, SPACE, toggles bit 1 - the game's PAUSE.
  The survey's script pressed SPACE at field 3150, before the game started: the game starts paused.
EXPERIMENT: the same script without the SPACE events, on main (no model change), 7,750 fields: the
"NOTICE! ARKANOID WAS CRACKED, COMPACTED AND ADAPTED FOR PAL-AMIGA" screen, the Taito title, then the
playfield (bricks, the Vaus, 1UP 00, HIGH SCORE 50000, the attract's GAME OVER). Oracle PASS, F EQUAL.
CLASSIFICATION: SCRIPT (not a model fault). The keyboard handshake it uses (SDR written in output mode
without waiting for SP) works today and after B.

=====================================================================================================
6. FIRE AND ICE (AFTER THE DATA DISK) - SCRIPT/TIME: THE LEVEL LOADS FOR A LONG TIME, THEN PLAYS
=====================================================================================================
SYMPTOM (survey): after the data disk and FIRE a map strip appears; the play area stays empty to 180 s.
EVIDENCE [established]:
- The loader ($0400-$0478 and $43xx-$4470, the data disk in DF0) reads whole tracks with WORDSYNC
  ($4489) and searches them for sectors; an instruction-fetch watch on its six error exits ($43BA-$43CE)
  and its success path over fields 5000-9000: 111 track reads started ($440A), 111 completed ($446E),
  ZERO errors. The tracks visited (cylinder*2+side): 40 34 28 ... 0 1 7 17 16 12 ... 17 16 17 16 ... 2
  - whole files read backwards, as the game lays them out.
- Run on main to 20,000 fields (400 s) with joystick input every 10 s after 190 s (no keys): the empty
  red area is the loading screen; then "PACK THEM BAGS", the ice level is played (Cool Coyote, score
  100, 250, 350), the GREAT SCORE table, the Graftgold title, the level again.
CLASSIFICATION: SCRIPT/TIME (not a model fault). The survey stopped at 180 s; the level needs about
four minutes of loading on this disk. [Whether that matches an original A500 is not measured; nothing
in the loader waits on a timeout.]

=====================================================================================================
7. THE SURVEY'S TWO BUGS, RE-CHECKED
=====================================================================================================
- Bug A (Pang, WORDSYNC): confirmed by the survey; variant A here uses the WinUAE-shaped rule (the
  starting DSKLEN write closes the gate) instead of the survey's "latch only while active"; t2 section 1.
- Bug B (Double Dragon, Shinobi with keys): CIA serial output; variant B here: SDR written with SPMODE=1
  starts a transmission of 16 Timer A underflows, then ICR SP; a write during it is queued; t2 s.2.

=====================================================================================================
8. NOT A MODEL FAULT
=====================================================================================================
- Double Dragon II: the ADF (survey 4.2; "z" is 0 bytes).
- Last Ninja 3's slow disk-2 loading: the program's own pacing (3a).
- Arkanoid's dark screen: the script's SPACE is the game's pause key (5).
- Fire and Ice's empty play area: the level's own long load (6).
- Script effects the survey already recorded (Samurai's CLI pause, mouse-driven menus).

=====================================================================================================
9. INPUTS (sha256)
=====================================================================================================
The full list (ROM and every ADF used) is evidence/inputs_sha256.txt.
