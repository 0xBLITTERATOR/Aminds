# ADR-0091 — External drives DF1-DF3 as machine profiles of the Amiga 500: the drives in the machine, behind a build option, the DF0 profile untouched

- Status: **RATIFIED by Francesco 2026-11-24, revision 3.1.** His words, as received, in the session's question dialog, to "Ratifichi l'ADR-0091 (drive esterni DF1-DF3 come profili di macchina, revisione 3.1)?": **"a: sì, ratifico (Recommended)"**; and to "Come trattiamo il timer che muove da solo la linea di DF3 (PBON)?", D-PBON (b) confirmed with consequences (1) and (2) as D4.6 states them: **"b: confermo la convenzione (Recommended)"** (releases/R0570_External_Drives_Profile/docs/gate2/risposte.md, "The ratification, 2026-11-24"; the sheet he read, docs/gate2/ratifica.md). The text ratified is the one at commit 2c0a9073 (this ADR revision 3.1 and the specification revision 3.1, releases/R0570_External_Drives_Profile/specs/external_drives_machine.txt); the ratification is recorded at 6d5e8475. Gate 2 ran blind on Opus in two attempts (both BLOCKED: docs/gate2/blind_review_1.md, blind_review_2.md; dispositions response_1.md, response_2.md), then a mechanical check of draft 3 (PASS WITH CONDITIONS, docs/gate2/mechanical_check_3.md; applied as revision 3.1, response_3.md).
  Placed here at R0570's Gate 3 (2026-11-24) from releases/R0570_External_Drives_Profile/docs/adr_0091_draft.txt, unchanged below this status line (R0566's practice for ADR-0088, R0567's for ADR-0089). The draft's status line before the ratification read "DRAFT, revision 3 (2026-11-24), R0570 Gate 1 rework after the blind Gate 2 attempt 2 (narrow; BLOCKED ...). NOT ratified."; that text is in the draft, unchanged. The dated notes and amendments of the table "Amends / Annotates" are applied in place in ADR-0020 (Amendment A1), ADR-0055 (Amendment A2), ADR-0061 (Amendment A3), ADR-0069 (Amendment A1), and as annotations in ADR-0022, ADR-0063, ADR-0015, ADR-0080 and ADR-0068, each at the sentence it names.
- Release: R0570 (External Drives P1; EXTERNAL_DRIVES_MILESTONE_STATE.md).
- Premises (his decisions, as received, 2026-11-24; releases/R0570_External_Drives_Profile/docs/roadmap/risposte_roadmap.md): "a: profilo di macchina (Recommended)"; "a: solo DF0, gli altri a scelta (Recommended)"; "a: motore, più segno di scrittura (Recommended)"; "a: solo nel menu, per ora (Recommended)"; Roadmap v2.4 "a: approvo (Recommended)", with R4 "b: tre (Recommended)" and R6 "a: fino a tre, DF1-DF3 (Recommended)"; R0570's G1 "a: nessuna modifica (Recommended)", M1 "b: dietro un'opzione spenta (Recommended)", M3 "a: solo PAL, quattro (Recommended)", M4 "a: una convenzione dichiarata (Recommended)". His R6 a accepted that "PBON's path to SEL3*" is needed without choosing a route (review B-1, C-9); D-PBON chose it: "b: convenzione dichiarata (Recommended)" (2026-11-24, docs/gate2/risposte.md).
- Model: Gates 2 and 3 on Opus, decided by the coordinating session under docs/guides/CONCURRENT_RELEASE_PROTOCOL.md rule 13 (P1 adds machine state). Rule 13's heading says "applied across Gates 2-4" while its bullets name Gates 2 and 3 only and its last bullet keeps Gates 0, 1, 5 on Sonnet; this release reads the bullets as the rule, so Gate 4 (the host acceptance, a mechanical run of section 12's tests) runs on Sonnet unless a Gate 3 or Gate 4 finding escalates (rule 13 second bullet) (review N-10). This draft was written on Opus 5.5 at Gate 1: a recorded rule-14 deviation.
- Specification: releases/R0570_External_Drives_Profile/specs/external_drives_machine.txt, revision 3 (review N3-1).
- Research: releases/R0570_External_Drives_Profile/docs/gate0_research.md ("G0 n"), docs/gate0/sources_r0570.md, docs/research/osd_drives/ (2026-11-16), and the Gate 2 response's PBON probe (docs/gate2/response_1.md, section B-1 evidence).

Grades: [SRC] an Authorized Technical Ground Truth sentence (Manifest §4.3.1), cited by node and line; [MODEL] Kickstart 1.3 or a title run on this project's model, evidence about the model and the software, not the hardware; [HOST-T] a host wall-time measurement of a scratch build; [INF] an inference, stated as one; [CONV] a convention, no source; [REPO] a fact of this repository at 2b1a3c27.

## Scope

Touched by Gate 3 (after ratification), all under the build option of D3:
- src/machine/am_drive.c, include/aminds/am_drive.h (a unit's own select line; the external identification answer);
- src/machine/am_bus.c, include/aminds/am_bus.h (three more wirings; the merged schedule and its invariant; the sense composition; the pins event to every unit; the two-selected decision; DF3's live select read and the pbon_sel3 counter, D4.6);
- src/machine/am_chipset.c (the pins PB4-PB6; the sense value taken as the bus composes it);
- src/machine/am_memory.c (hook site A: the pbon_sel3 count on a CIA-B CRA write, through a bus entry, D4.6);
- src/machine/am_machine.c, include/aminds/am_machine.h (the profile member and objects; three drives; the entries with a unit; the hash; the line's unit taps);
- tools/refexport/refexport.c, tools/refexport/refexport_main.c, tools/refexport/refexport.h (a machine-profile option and a unit on the script's disk insert, in the XD exporter only);
- CMakeLists.txt (the XD libraries and exporter, as aminds_machine_cores is built, CMakeLists.txt:75-99);
- **src/hal/rpi4/CMakeLists.txt, one option and its definition block**: the board option AMINDS_EXT_DRIVES, OFF by default, and inside `if(AMINDS_EXT_DRIVES)` an `add_compile_definitions(AM_EXT_DRIVES=1)` that reaches EVERY unit of the image (machine and HAL alike: am_machine_t, am_bus_t, am_drive_t and am_machine_profile_t change layout under it, and guest.c:140 and main.c use am_machine_t, so a machine-only definition would put two layouts in one image), as AM_CORES is set "on every unit" (src/hal/rpi4/CMakeLists.txt:843-847). It is the ONLY src/hal/ change of this release, and it changes no default image (reviews C-6, C2-2);
- the tests and structure checks of the specification's section 12, each amended where it lives.
Not touched: reference/, golden/, tools/oracle/, every other file of src/hal/ and src/hal/rpi4/, the firmware.

## Context

1. The A500 takes up to three external drives on its external port [SRC: node0003:36-38; node00FB "For A1000, A500, A2000 and A3000"; node0112:19 "A maximum of 3 external devices may reside on this interface, but specific implementations may support fewer external devices"]. node00FB also says "Not all select lines may be implemented" (:35); that all three reach the A500's DB23 is therefore [INF] from the pin table's lack of an A500 exception (review N-2). They are selected by CIA-B PB4-PB6 = SEL1*-SEL3* [SRC: node0117, node014A, node018F Table 8-5, node012E:57]. Each drive latches MTRXD* at the falling edge of its own select [SRC: node018F:48-59; node01AA MTRXD-].
2. The shared lines are driven by a SELECTED drive: TK0- (node01AA:27), WPRO- (:41), INDEX- (:47), DKRD- (:71), CHNG- (:89), and RDY- "indicates the selected disk is installed and rotating at speed" with the motor on (:33-35) [SRC]; the lines are bidirectional with a 1 kOhm pull-up (node01A9). That an UNSELECTED drive drives none of them ("only") is ADR-0055 D2's ratified reading of those sentences, not a sentence itself (review N-3).
3. **The identification** (review B-2). The sequence is 32 select/read-RDY/deselect iterations with the motor off, most significant bit first [SRC: node01AB:20-32; node0111:17-27]. The value: node0111 gives "$0000 0000 - no drive present", "$FFFF FFFF - Amiga standard 3.25 diskette" (:31-32) and "The serial input data is active low and must therefore be inverted to be consistent with the above table" (:38-39) [SRC]; node01AB's table gives "Reserved ($0000 0000)" (:51) and "Amiga standard 3.25($FFFF FFFF)" (:52) and states no inversion. That is **SRC-DK1** (ADR-0055 :384, PROPOSED at R0449, "source conflict, no model impact"). Resolved here by GATE0_RESEARCH_PROTOCOL rule B-ii (weigh each source on the specific claim): node0111 is the only node that speaks to the polarity of the bits on the wire, and node01AB's silence on polarity is an abstention, not a vote; the RKRM's `resources/disk.h` (V37 edition, Release 2 includes; docs/research/osd_drives/sources_ground_truth.txt B) defines DRT_AMIGA 0x00000000 and DRT_EMPTY 0xFFFFFFFF, which are the RAW bits and agree with node0111's table after its inversion - for the $0000/$FFFF pair ONLY: disk.h's DRT_37422D2S (0x55555555) equals the $5555 5555 label of both nodes WITHOUT inversion, so disk.h supports node0111's inversion only for the pair this ADR uses (review N2-4; carried to R-XD-525); node01AB read literally (no inversion) would decode an absent port's pull-ups as "Amiga standard", the reading ADR-0055 already rejected; and [MODEL] Kickstart 1.3 mounts a drive that pulls RDY* low on every bit and ignores one that leaves it high (docs/research/osd_drives/experiment_results.txt 2.2). SRC-DK1 is therefore load-bearing from this ADR, resolved for node0111, and its row is restated (Amends, ADR-0055 A2).
4. CIA-B timer A with CRA bit 1, "PBON 1 = Timer A output on PB6" (node0146:23), drives PB6 with no PRB write [SRC: node0135:18-19, node0147:18-21]; in pulse mode the output is one cycle high after an underflow, in toggle mode it flips at every underflow and "is set high whenever the timer is started" [SRC: node0136]. PB6 is SEL3*.
5. The machine has DF0 alone, by ADR-0055 D1's ratified configuration [REPO: docs/adr/0055-disk-sense-lines-no-drive.md:3]. The chipset applies SEL0* to DF0's answer and reads no other select (am_chipset.c:3620-3668, :3684-3712; ADR-0055 D2 row "SEL0* = 1" and D3) [REPO]. The drive is told of its pins only at PRB/DDRB writes (hook site A, am_memory.c:755-757) and at the RESET clause (site B, am_machine.c:829); PB7's timer paths have no hook because PB7 is read live at SEL0*'s fall (ADR-0061 A1 closure rows P5, P6, docs/adr/0061-drive-and-medium.md:1156-1157); PB6 is "irrelevant" (row P7, :1158) [REPO].
6. The machine profile is a const descriptor with one member; "storage devices | none modelled yet" (ADR-0020 D1-D3, docs/adr/0020-machine-profiles.md:52-82, :121-129) [REPO].
7. On the host model (2026-11-16, main 47e73207, a scratch patch): one identification burst per external line at boot; a non-answering drive never selected again and the run byte-identical to none; a standard drive mounted, polled and, with a diskette, shown by Workbench; about 23 KB of guest RAM a drive; with one attached the new machine FAILS the Oracle against today's Reference on all three titles; with none attached it is byte-inert on the goldens [MODEL; experiment_results.txt 2-3]. These predate R0563 and R0565 (R-XD-NUMBERS).
8. Cost (2026-11-16): a per-drive compare loop +2.8 % host wall time with nothing attached; one merged earliest-boundary word +0.3 %, and -0.1 % with DF1-DF3 attached and idle [HOST-T: refexport, State of the Art 3,000 fields, three runs each; the base runs spread 16,886-16,933 ms, i.e. 0.28 %, so +0.3 % is WITHIN the base's own spread and is read as "not measurable", not as a cost] (review N-4). The board was not measured.
9. PBON in software [MODEL] (docs/gate2/response_1.md, B-1 evidence; docs/gate2/pbon_probe/): in runs of the new machine from power-on with Kickstart 1.3, no CRA or CRB write of either CIA sets PBON - Workbench 1.3 6,000 fields (Kickstart's boot writes CIA-B CRA never IN THIS RUN: DF0 only, no input, 6,000 fields (review N2-5)), State of the Art 12,800, Capricorn One 12,000, Eon disk A 6,000. Only the paths those runs execute are covered (no input; DF0-only profile; no static proof over the ROM). Games do program PBON on CIA-A (Double Dragon and Shinobi, CRA = $57, ADR-0022 A2.1), which is the parallel port's PB6, not SEL3*.

## Decision

### D1 - External drives are machine profiles; the Reference and the Oracle stay on DF0

1. DF1-DF3 are added to the new machine as machine profiles (Manifest §2.4, §15.2). The Frozen Reference gains nothing (§2.3.1).
2. The profile with no external drive is the acceptance set's profile. The Oracle runs on it at epsilon = 0, and its output is byte-identical to the machine's before this ADR (D9).
3. **The criterion for a profile with external drives** (G1 a; no Manifest change). It is accepted when:
   (a) every Authorized fact of Context 1-4 is a host test that passes;
   (b) Kickstart 1.3 on the model with that profile shows each of these, at this release's commit (review C-8): one identification burst per external line (attached or not); the UNATTACHED external lines of a profile are selected only in that burst (every attached unit answers, D4.3, so "a unit that does not answer" has no case in this model; review C2-5); a unit that answers is mounted and polled; with a medium in it, its CHNG* is cleared and its track reads are above zero. The figures (fields, counts, free memory) are RECORDED, not asserted; the DF1 medium is named in the record (2026-11-16 used *Eon (The Black Lotus)* disk B); nothing is written to a card or to a committed file but counts and hashes;
   (c) two host runs are identical at every barrier (§4.4);
   (d) at P3, the board's hash stream equals its host run (ADR-0070).
   It is NOT claimed correct against the Reference (R-XD-PROFILE).
4. Only Amiga-standard 3.5-inch external drives (identification $FFFF FFFF after node0111's inversion) are modelled; others need the shift register (node0111) and are out of scope (R-XD-525).

### D2 - The profile carries the number of external drives (ADR-0020 Amendment A1)

1. am_machine_profile_t gains `ext_drives` (0..3), which CONTROLS the wiring of DF1..DF(ext_drives) at am_machine_init_with_profile (ADR-0020 D2 holds).
2. **Four PAL objects** (M3 a): am_machine_profile_a500_pal (0; the new member 0), am_machine_profile_a500_pal_df1 (1), am_machine_profile_a500_pal_df1_df2 (2), am_machine_profile_a500_pal_df1_df3 (3). am_machine_profile_a500_ntsc keeps 0.
3. Each answers Manifest §15.3: "an Amiga 500 with n external Amiga-standard 3.5-inch drives". The drives are consecutive from DF1 [INF: node0110's "the drive select lines are shifted as they pass through a string of daisy chained devices"].
4. am_machine_init keeps its meaning (ADR-0020 D4); no setter (D1, D5). How a board image chooses an object is P2's.
   > **[ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-25.]** Annotation (ADR-0092 D2-D3): the board's choice is ADR-0092's: an XD board image reads /aminds/drives.txt once before the composition and composes with the profile object it names (guest_set_machine_profile, a stage setter read only by guest.c's composition; no field of a profile and nothing in a composed machine is set).
5. ADR-0020's §15.2 row "storage devices" becomes "carried: the number of external Amiga-standard drives, 0-3 (ADR-0091 D2)".

### D3 - Behind a build option, off by default (M1 b)

1. Every change of this ADR in src/machine/ and include/aminds/ is compiled only with AM_EXT_DRIVES, as R0541's schedule was with AM_CORES (CMakeLists.txt:75-99).
2. Without AM_EXT_DRIVES the machine's code is today's. **The identity is proved by the differential method of R0566 and R0567, by citation** (review C2-1): releases/R0567_USB_Board_Probe/tests/host/build_identity_r0567.sh's header and releases/R0566_USB_Sources_And_Move/tests/host/build_identity_r0566.sh - B = the main commit R0570 is built on at Gate 3 (not 2b1a3c27, which will have moved), R = R0570's commit; each extracted by `git archive` into ONE fixed directory outside every repository and built into the SAME build-directory paths (equal paths keep debug information equal; outside a repository AM_BUILD_ID reads "unknown-dirty" for both, so the identity string embedded in refexport, refexport_new (CMakeLists.txt:2182-2212, tools/build_identity.cmake) and the board-hash banner (src/hal/rpi4/CMakeLists.txt:1052-1060) is equal at B and R); SOURCE_DATE_EPOCH fixed; then (a) the board images kernel8.img and the ELFs of the shipped and board-hash recipes cmp-identical at B and R; (b) on the host, the machine objects and the refexport and refexport_new binaries compared after `objcopy --strip-debug -R .note.gnu.build-id` (the build-id is very likely computed over the DWARF [INF]; one pair at Gate 3 settles it). src/machine, include/aminds and tools/refexport use no __LINE__, __FILE__ or assert() [REPO: grep at d6309254, none (review N2-12)]; Gate 3 re-greps.
   > **[Amended by ADR-0091 A1 (R0572), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.]** (A1.3; A1.6 row 3) And the HAL's: the proof of OFF builds is the R0569 recipe plus -DAMINDS_EXT_DRIVES=OFF, cmp-identical to the delivered image, and the differential method on H, the boot kernel and the host objects, both sides OFF explicitly.
3. The host builds aminds_machine_xd (AM_EXT_DRIVES) and aminds_machine_cores_xd (AM_CORES AM_EXT_DRIVES), their definitions PUBLIC so every consumer (refexport_xd, the tests) compiles the same layout, as the cores libraries' are (CMakeLists.txt:77-81, :97-99) (review C2-2); the release's tests and its Oracle runs use them.
4. The board option AMINDS_EXT_DRIVES (default OFF) is one option and its definition block in src/hal/rpi4/CMakeLists.txt, AM_EXT_DRIVES on every unit (Scope; review C2-2); no delivered image turns it on before P3. A board build with it ON and no P2 composes am_machine_profile_a500_pal. *(DATED CORRECTION 2026-11-24, his answer to R0570 Gate 3's question on 12.9, as received: "b: spostarlo a P3 (Recommended)"; docs/gate3/risposte_gate3.md: this last sentence is NOT buildable in R0570 - src/hal/rpi4/main.c:257 pins sizeof(am_machine_t), which ext[3] changes, and R0570 does not touch main.c. The board build with the option ON, and the specification's 12.9 obligation that rests on it, MOVE TO P3 as an obligation: P3 must edit main.c to switch the drives on in the shipped image, builds it there, and compares the hot loop's object code there. R0570 stays on the PC.)*
   > **[Amended by ADR-0091 A1 (R0572), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.]** (A1.2, A1.4; A1.6 rows 1, 2) The default is COMPUTED, ON for the shipped configuration (SMP_CORES's research and bench deny terms plus AMINDS_USB_HOST); "default OFF" and "no delivered image turns it on before P3" end at P3's freeze. The dated correction above is discharged: the hot loop is compared on the shipped image (tests/host/hotloop_r0572.sh).
   > **[ADR-0092 (R0571), RATIFIED by Francesco 2026-11-24 ("a: ratifico (Recommended)"); placed 2026-11-25.]** Annotation of the dated correction above (ADR-0092 D9.2, D12.1; his H1 "a: sì, tutte e tre (Recommended)"): P2 (R0571) gives main.c's size assertions their AM_EXT_DRIVES arm (5,099,392 bytes with AM_CORES, 1,524,704 without) and builds the XD board image, recording the hot loop's object-code comparison as information only; 12.9's obligation, on the image P3 ships, stays P3's (R-XD-HOTLOOP).

### D4 - Four drives of one code (ADR-0061 Amendment A3; ADR-0055 Amendment A2; ADR-0022 annotated)

1. am_machine_t carries `drive` (DF0, unchanged in place) and `ext[3]` after it, before the padding to Denise; R0541's assert (am_machine.h:178-179) is kept.
2. Each drive has a select bit, `sel_pin`, fixed when the drive is initialised as a unit (am_drive_init sets $08; the unit initialiser sets $10/$20/$40 for DF1/DF2/DF3 whether or not the unit is attached) (review N-6). Every test of SEL0* in am_drive.c (:794-795, :952) tests the drive's own bit. DF0's stored pins mask stays AM_DRIVE_PIN_MASK $8F; a unit's is $87 | sel_pin, its reset value likewise.
3. **The external identification** (ADR-0055 D1 (iii) in scope): an external drive answers RDY* LOW while its motor latch is off. **[INF]** (review B-2): it is the reading of node0111's "$FFFF FFFF - Amiga standard" after its inversion, constant over the 32 iterations, so no shift register is needed for this one identification. With the motor on, RDY* low exactly when a diskette is in, as DF0 [SRC: node0110 pin 1; node01AA RDY- :33-35]. DF0 keeps C-DK2.
4. **The sense lines are composed in the bus** (review C-7): the bus reads the pins, ANDs the answers of every attached drive whose select is low, $3C with none selected [the AND of two: INF]; with no drive attached it returns today's composed result ($38 with SEL0* low, $3C otherwise). The chipset takes the value as the bus composes it; ADR-0055 D2's row "SEL0* = 1" and D3 (the chipset applies SEL0*) and ADR-0022 D2 (CIA-A's port A input) are amended/annotated in the XD build: the select's application moves from the chipset to the bus, the values on the DF0 profile unchanged.
5. **The pins**: am_chipset_disk_drive_pins also returns PB4-PB6; am_bus_drive_pins_event tells every attached drive, DF0 first, every unit told even if one refuses, the first refusal returned.
6. **PBON's path to SEL3*** (review B-1; his D-PBON). PB6 = SEL3* moves without a PRB/DDRB write on four paths (the closure rows of ADR-0061 A1, rewritten): P7a a CIA-B CRA write that sets or clears PBON, changes OUTMODE, or sets START (starting drives the toggle high, am_cia.c:753-756); P7b a TAHI write in one-shot mode (load and start, am_cia.c:610-628); P7c a timer-A underflow (toggle flips, pulse rises, am_cia.c:99-123); P7d the pulse's fall at the next E period (am_cia.c:138-139). P7c and P7d happen inside am_chipset_tick's E tick (am_chipset.c:8268-8269), before the drive compare (am_bus.c:130 then :176); the chipset and the CIA may not call the bus (check_bus_discipline.sh; ADR-0061 D3.6). Two options were designed (docs/gate2/domande.md); he answered (b) on the question recorded in docs/gate2/risposte.md. Option (a) is recorded under Alternatives, as designed and rejected for now; register row R-XD-PBON is the trigger that reopens it.
   **Decided: (b), a declared convention with a trigger** (his D-PBON, 2026-11-24, as received: "b: convenzione dichiarata (Recommended)"; the question as shown to him is recorded verbatim in docs/gate2/risposte.md). Revision 3 restates (b)'s consequences (review B2-2), which the question did not state; his confirmation of (b) as restated is asked on the ratification sheet (docs/gate2/ratifica.md).
   - The convention [CONV]: a SEL3* edge made by timer A alone (P7a-P7d) is not a drive event. DF3's motor latch and step are taken only at the PRB/DDRB/RESET events, from the pins as they are at that event (PBON's output then included). DF3's work gate at its own word boundaries reads SEL3* LIVE (one pins read per DF3 boundary while DF3 spins): with SEL3* low DF3 reads and stores as a selected drive; **with SEL3* high at a DF3 boundary the bus passes live_sel = 0 and the drive calls end_run first** (end_run is static in am_drive.c, :480; spec 4.4, 5.5b.2; review C3-1) (the written run ends, as D5.2's run end on a select rise does in the pins event, am_drive.c:870-872), so a deselect inside a write cannot leave a gap inside one run (am_drive.c:535-547, :409-470: decode_run would otherwise treat the unwritten gap as part of the run).
   - **The declared consequences** (what the model does differently from the hardware, review B2-2):
     (1) **the motor latch is late or lost**: prev_pins keeps the select from the last event; at the next PRB/DDRB write the motor latches MTRXD* as it is at that write ONLY IF the select stored at the last event is high and the live select is low then; otherwise the timer-made fall is lost and DF3's motor does not change - in particular a fall pending at a RESET is lost (the reset stops every motor), and a fall that follows a timer-made rise is lost (review N3-3);
     (2) **the run end on a timer-made deselect comes at DF3's next word boundary** (at most 111 colour clocks after the rise, while DF3 spins), not at the rise itself; with the end_run above, no run carries a gap.
     A program that never sets CIA-B PBON while DF3 is attached sees no difference.
   - The trigger: software that drives SEL3* with PBON while DF3 is attached. The bus counts, at site A, every CIA-B CRA write with PBON set while DF3 is attached (`pbon_sel3`, saturating, hashed); a non-zero count on any run he makes, or a source showing such software, fires register row R-XD-PBON. **Its readers** (review C2-4): refexport_xd prints `twosel` and `pbon_sel3` in its footer (spec 10.4), recorded by 12.7; on the board a status-line field for both is an obligation carried to P3.
   - Cost: zero per colour clock in every profile; one pins read per DF3 word boundary while DF3 spins (one per 112 colour clocks); one test at site A per CIA-B CRA write.
   - The closure table's P7 becomes "P7 (P7a-P7d): PB6 moved by timer A: not an event, by convention [CONV], R-XD-PBON; DF3's work gate reads SEL3* live"; check_drive_event_closure.sh gains a clause pinning that DF3's boundary reads the pins live and that pbon_sel3 is written at site A only.
   The evidence shown to him: Context 9 and docs/gate2/response_1.md (B-1), as the question words it (docs/gate2/risposte.md); the question's "nessuno accende PBON ... Kickstart all'avvio non scrive mai quel registro" was scoped too broadly: it holds in those runs (DF0 only, no input), as Context 9 says (review N2-5).
7. **The schedule** (review C-3): the bus keeps one word, `drv_next`. **The invariant: drv_next is the minimum of next_boundary_cck over the attached drives, at every colour clock.** It is recomputed exactly after a match, after every pins event, after a reset or DRESB of any unit, after an attach, and after an insert or eject. Every match and every recompute REFUSES (AM_ERROR_NOT_INITIALIZED) an attached drive whose next_boundary_cck is below the current colour clock: a stale merged word fails loudly instead of starving a unit. At a match the refusal propagates out of enter_one_cck exactly as the drive's own refusal (I-1) does today, am_bus.c:170-182 (review B2-1: revision 2 cited :163-166, which hold I-4's equality rule and no refusal). **Site A discards the pins event's status** (`(void)am_bus_drive_pins_event(memory->bus);`, am_memory.c:757, on the ground that the entry is "total", :746-753), so the recompute there gets a loud path at zero per-colour-clock cost: a refusing recompute sets drv_next = cck + 1, so the very next enter_one_cck matches and its match-time check refuses, within one colour clock; am_memory.c:746-753's justification is amended where it lives (under XD the entry is total except for that refusal, which surfaces at the next colour clock). Site B (am_machine.c:829) and the insert/eject entries propagate the status directly. Per colour clock the bus makes one load and one compare (ADR-0061 A1).
8. **Reset and DRESB**: every attached drive takes am_drive_reset and am_drive_dresb as DF0 does [SRC: node018F "All drive motors turn off after system reset"; node01AA DRESB-]. The external drives' "write protecting themselves" at DRESB is not modelled, as C-DM14 states for DF0 (am_drive.c:708).

### D5 - Two drives selected at once: a declared convention, decided in the bus (M4 a; review C-1)

1. No source says what DKRD and INDEX carry with two drives selected [G0 2, G4]. The model's convention [CONV]: **the lowest-numbered serving drive (selected, spinning, loaded) delivers its read word and its index pulse; the others deliver nothing.**
2. **The bus decides**, in its dispatch at a match (D4.7), not the drive: the drive gains no bus pointer and calls no am_bus_* function (check_bus_discipline.sh; ADR-0061 D4.4). For each due unit the bus computes `deliver` = no lower-numbered attached unit is serving, and calls the drive's boundary entry with it (a flag argument of a new entry am_drive_word_boundary_ex; the unit-less am_drive_word_boundary keeps its signature and means deliver = 1). With deliver = 0 the drive does everything but the two deliveries (am_drive.c:575, :592).
3. `twosel` (bus, uint32_t, SATURATING at UINT32_MAX as bad_sectors saturates, am_drive.c:465 (review N-7)) counts the boundaries at which unit u is ITSELF serving and the bus called it with deliver = 0 (review C2-3: not a spinning but deselected unit; for DF3, serving uses its live SEL3*, D4.6). Such a boundary COUNTS whether or not it is in the write branch: suppression is about reads, writes follow node01AA's "Data is written only to selected drives" (every serving drive stores the presented word) [SRC].
4. M4 b's cost as stated at Gate 0 ("a stream no software can use") was an unflagged inference (review N-11); it is [INF].

### D6 - The machine's entries take a drive (ADR-0061 D6; ADR-0063 D2(e); ADR-0069 D3)

1. New entries with a unit (0..3): insert, eject, writes-quiet, medium identity. A unit above ext_drives is AM_ERROR_INVALID_ARGUMENT. The unit-less entries mean DF0.
2. The read of a drive's light state (motor latch, last_write_cck) is DEFERRED to P3, its consumer (review N-8).
   > **[Amended by ADR-0091 A1 (R0572), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.]** (A1.1; row 4) Discharged: am_machine_drive_light_unit, one read-only entry under AM_EXT_DRIVES.
3. The taps: under XD the line (am_line_attach, am_machine.c:1152-1153) attaches unit taps for BOTH streams - the medium's sector write tap and the track-write tap - whose callbacks take the unit; for units 1..3 the unit is folded FIRST, as a one-byte FNV input, before the fields DF0's fold carries; DF0's fold is unchanged (two 16-bit FNV inputs for the track tap, :1117-1118; the record and bytes for the sector tap, :1100-1107). The unit-less setters keep receiving DF0's events (review C-2). How a drive passes its unit to the callbacks: the drive's own `unit` identity field, set by its initialiser (spec 4.1; [DECIDE-G3] at most on its width) (review N2-10).

### D7 - The hash (ADR-0069 amendment; review C-2)

1. With no external drive attached, every group is computed exactly as today, in the XD build too.
2. For each attached external drive, DF1 first, at the end of group 5: exactly DF0's group-0 drive word (am_machine.c:1362) followed by exactly DF0's group-5 list (am_machine.c:1416-1420: chng, prev_pins, rot_hold, word, trk_cyl, trk_side, trk_valid, wspan_first, wspan_len, wspan_last, recording, last_write_cck, bad_sectors, trk_len, next_boundary_cck, medium present, medium_id); then `twosel`, `drv_next` and `pbon_sel3`. The drives' sel_pin and external (and unit) are identity and are HASHED once per attached unit after its list (review C2-8: `external` decided hashed, so check (1) sees every new member hashed). Their streams reach group 5 through D6.3.
3. check_hash_coverage.sh: its coverage table gains entries for am_machine_t.ext, am_bus_t.ext, drv_next, twosel, pbon_sel3, am_drive_t.sel_pin, external and unit (all hashed, D7.2; review N3-4 - **DATED CORRECTION 2026-11-24, his answer to R0570 Gate 3's question V2, as received: "a: approvo la correzione (Recommended)"** (docs/gate3/risposte_gate3.md): am_bus_t.ext is NOT hashed; it is a host pointer, and hashing its value would make the hash differ at every execution and break D1.3 (c)/(d) and ADR-0069 D2's rule for host pointers; it is EXCLUDED BY NAME in the HASH-EXCLUSIONS table (src/machine/am_machine.c:1434) with that reason, and the units it wires are hashed by content at the end of group 5, as D7.2 says; the members that are state - am_machine_t.ext, drv_next, twosel, pbon_sel3, sel_pin, external, unit - are hashed; R-XD-HASHEXT closed); clause (4) (the track-write tap called once in src/) is amended to the unit tap's one call; a perturbation test on ext[0]: each member that check (1) counts as hashed, changed alone, changes the barrier hash (trk and medium are excluded by name, am_machine.c:63-64, and reach the hash through their streams) (review C2-8).

### D8 - The exporter (refexport_xd; review C-5)

1. `--profile` is R0512's (per-field host time, refexport_main.c:12, :30; refexport.h:56; refexport.c:592) and is not reused. The machine profile is chosen by a new option, `--machine-profile a500_pal | a500_pal_df1 | a500_pal_df1_df2 | a500_pal_df1_df3`, which exists only in refexport_xd (refexport_main.c in scope); default a500_pal.
2. The script's `disk insert` takes an optional unit `df0`..`df3`, DF0 when absent. The exporter's state keeps, per attached unit, its own pair of medium buffers and its `inserted` pointer, with R0525's exclusive-writer rule applied per unit (refexport.c:97-99, :270-288). The log line is today's for DF0 and names the unit otherwise; a unit not in the profile is a script error.

### D9 - What does not change

- The Frozen Reference, its golden output, the Oracle tool and its epsilon = 0.
- The DF0 profile's output: frames, audio, progress, the per-cycle bus trace and the barrier hash stream are identical to the pre-ADR machine's in the XD build; without the option, the images are identical as D3.2 states.
- src/hal/: nothing but the one option and its definition block of D3.4.
- ADR-0031's controller: unchanged.

## Amends / Annotates (dated notes at ratification)

| ADR | clause | how |
|---|---|---|
| ADR-0020 | D2 "Today the controlled set is the video standard alone" (:78); D3 "Two profiles ship" (:80); §15.2 row "storage devices" (:128) | Amendment A1: D2 here |
| ADR-0055 | D1's configuration (:3) and option (iii); **D2 row "SEL0* = 1" and D3** (the chipset applies the select); **SRC-DK1** (:384): "source conflict, no model impact, PROPOSED" becomes "load-bearing from ADR-0091; resolved for node0111 by rule B-ii (Context 3)"; register row "D1's configuration" (:385), trigger fired | Amendment A2 |
| ADR-0061 | D3.1, D3.4-D3.6, D4.4, D6; A1's closure table (P7 restated: P7a-P7d not events, by convention, R-XD-PBON); **E-DT1** (:1416, row :1560) and **CONV-DT1** (:1309, :1444, row :1566): the licence becomes PB0-PB5 through P1-P3, PB6 and PB7 read live (PB6 at DF3's boundaries, D4.6); "Future implications" on DF1-DF3; tests/check_drive_event_closure.sh's header (:14-21) updated to match (review C2-7) | Amendment A3 |
| ADR-0022 | D2 (CIA-A port A input composed by the chipset); its Amendment A1 (R0561, held): R0561 rewrites am_chipset_disk_drive_pins (r0561-gate3 am_chipset.c:3497-3530, the exact copy of CIA-B), and XD adds PB4-PB6 to it and two new per-run callers (the sense composition, D4.4, and DF3's live read, D4.6). **Whichever of R0570 and R0561 lands second** carries PB4-PB6 into R0561's version of the function and measures the exact-copy cost at both new sites, OR reads PB3-PB5 from the stored CIA (no timer moves them, E-DT1 as amended) and only PB6 exactly; R0561's register row is annotated at this release's freeze (review C2-6) | annotated |
| ADR-0069 | the groups (D3, D4), check (4) | an amendment: D7 here |
| ADR-0063 | D2(e), the medium's write tap | annotated: D6.3 |
| ADR-0015 | D8, wiring set once at init | annotated |
| ADR-0080 | D3.3 (the placement drive, padding to 128, Denise; am_machine.h:137): ext[3] placed between drive and the padding, the assert kept (review N2-7) | annotated |
| ADR-0068 | D1 (process-wide taps, one machine per process): two new process-wide unit taps, under the same one-line-per-process rule (review N2-7) | annotated |

## Alternatives considered (Manifest §7.5; review C-7)

- **Where the drives' variance lives**: a Reference extension (option C of 2026-11-16, needs a Manifest ruling) - not chosen ("a: profilo di macchina"); always compiled (M1 a) - rejected by M1 b.
- **Where the sense value is composed**: (i) in the chipset, which would need the chipset to read the bus's drives (forbidden direction, ADR-0061 D3.6); (ii) in the bus (chosen): the bus already owns the wiring and composes for a bench bus; (iii) in each drive, ANDing into a shared word (a drive reading another's output; rejected).
- **Where the hash of the externals goes**: (i) new groups 8-10 (would change the chain's length and so the DF0 profile's barrier hash; rejected); (ii) appended to group 5 only when attached (chosen: DF0 unchanged).
- **The PBON route** (D4.6): (b) chosen; (c) a per-colour-clock PB6 poll (rejected: violates D4.7's one load and one compare); (d) a CIA callback into the bus (rejected: check_bus_discipline.sh); and
  **(a) The PB6 watch - designed at revision 2, REJECTED FOR NOW by his D-PBON (b); reopened if R-XD-PBON fires.** As designed:
   - Origin and arming: hook site A (am_memory.c, after a successful CIA-B write) is extended, under XD and only when DF3 is attached, to the registers CRA and TAHI: after such a write the bus is told (am_bus_drive_pbon_write), which raises the pins event at once (P7a, P7b: the output moved with the write, the event anchors at now + 1 exactly as a PRB write's does, am_drive.c:878-884) and sets `pb6_watch = (DF3 attached) && (CIA-B CRA has PBON)` through a chipset query (am_chipset_pb6_timer_driven), so the bus reads no CIA field. Site B (the RESET clause) and attach recompute it too (a reset clears CRA). ADR-0022 is annotated: CIA-B's CRA/TAHI writes are drive events when DF3 is attached.
   - Consumption: while pb6_watch is set, the merged word drv_next also carries the next E tick (the next colour clock with cck % AM_TIMING_E_PERIOD_CCK == 0), `pb6_next`. At a match the bus FIRST serves every due drive boundary at `now`, THEN, if now == pb6_next, reads the pins once, and if PB6 differs from DF3's stored select bit raises am_bus_drive_pins_event, then advances pb6_next by 5 and recomputes drv_next. P7c and P7d are covered because each happens at an E tick and the watch reads after that tick's am_chipset_tick.
   - Anchor arithmetic: the event is raised after every drive boundary at `now` has been served and after the E tick at `now` has run, so the premise of am_drive_pins_event (am_drive.c:878-884: "enter_one_cck has ALREADY COMPLETED for colour clock `now`" for everything the drive reads) holds; a boundary due at `now` has moved its next_boundary_cck past `now`, so rot_hold = next_boundary_cck - (now + 1) is in 0..111 (I-2 holds; the reviewer's 255 cannot arise). The difference to the hardware is the one ADR-0061 A1's H-DT1 already records for PB7: the drive sees the edge at now + 1, not inside `now` (hypothesis H-XD1).
   - Cost: DF3 unattached: ZERO per colour clock (pb6_watch is never set; drv_next's formula is the units' minimum alone; site A tests `bus->ext[2] != NULL` only on a CIA-B CRA/TAHI write). DF3 attached, PBON clear: zero per colour clock. DF3 attached, PBON set: one extra match every 5 colour clocks (a pins read and one compare), for as long as PBON stays set. Under R0561 (held), the pins read is made on the exact CIA-B copy (am_chipset_cia_exact, r0561-gate3 am_chipset.c:3505-3513), which advances a copy by the deferred E ticks at each poll; that cost is unmeasured.
   - The closure table rows P7a (site A, CRA), P7b (site A, TAHI), P7c and P7d (the watch) replace P7; check_drive_event_closure.sh's field set is extended: clause (1) gains `cra`, `ta.pb_toggle`, `ta.pb_pulse` (assigned only in am_cia.c); clause (5) gains the bus's watch site and am_bus_drive_pbon_write's one caller in am_memory.c (exactly two new sites); a new clause (6) pins the writers of pb6_watch (site A's entry, site B, attach).
   - R0561's rebase obligation: whichever of R0570 and R0561 lands second makes the watch's pins read exact under the lazy CIA, either by R0561's horizon returning 1 for CIA-B while pb6_watch is set (every E tick evaluated) or by the exact copy as R0561 already reads the pins; the choice is measured and recorded by that release's Gate 3, and R0561's register row is annotated.
- **Where the two-selected suppression lives**: (i) in the drive, reading another drive (rejected, C-1); (ii) in the bus's dispatch with a flag (chosen); (iii) in the chipset, ignoring a second delivery in the same CCK (rejected: the chipset cannot tell units apart and the boundaries of two units need not coincide).
- **The schedule**: per-unit compare loop (+2.8 % [HOST-T]; rejected).
- **NTSC objects** (M3 b), **every selected drive delivers** (M4 b), **a settings field** (contradicts ADR-0020 D1): rejected.

## Consequences

- The DF0 profile is proved identical on the host; the new code is off in every default image until P3.
  > **[Amended by ADR-0091 A1 (R0572), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.]** (row 5) True until P3's freeze; after it the default images carry the drives.
- A machine with external drives has less guest RAM [MODEL].
- The board cost of D4.7 and of DF3's live select read is unmeasured until P3's sitting.

## Acceptance obligations (host; the specification's section 12)

1. The identity of D3.2.
2. In the XD build with the DF0 profile: the host Oracle at epsilon = 0 on the three titles; the per-cycle bus trace and the barrier hash streams equal to the default library's.
3. Every Authorized fact of Context 1-4 a host test; D5's convention and counter; D4.7's invariant and its refusals, with mutants (the recompute dropped after a pins event, after an insert, after DRESB) that must fail; D4.6 (b)'s tests (a PBON-made SEL3* fall does not latch DF3's motor until the next PRB/DDRB write, and is latched then on the live MTRXD* only if the stored select is high and the live select low; a fall pending at a RESET, or following a timer-made rise, is lost and leaves the motor unchanged (review N3-3); a PBON-made rise during a write ends DF3's run at its next boundary; a deselect and reselect inside one write produce two runs, no gap decoded (review B2-2); DF3's work gate follows a PBON-held SEL3*; pbon_sel3 counts and saturates).
4. D1.3 (b)'s facts at this commit, and the host cost re-measured under the timing lock (spec 12.7, review C2-5), so R-XD-NUMBERS closes in full.
5. Two runs of each external-drive profile identical at every barrier; the cores variant equal to the single-core one.
6. An OBLIGATION, not a test (review N-9): the object code of the per-colour-clock function in the XD board build is compared with the default build's and the difference explained in the Gate 3 record.
   > **[Amended by ADR-0091 A1 (R0572), RATIFIED by Francesco 2026-11-25 ("a: ratifico (Recommended)"); placed 2026-11-25.]** (A1.4; rows 6, 7) Discharged by tests/host/hotloop_r0572.sh. R-XD-LIGHT and R-XD-BLINK stand, declared in ADR-0086 A3.8, A3.10.

## Register rows it opens

R-XD-PROFILE, R-XD-TWOSEL, R-XD-LIGHT, R-XD-BLINK, R-XD-NUMBERS, R-XD-525, R-XD-HOTPLUG, and **R-XD-PBON** (D4.6: software that sets CIA-B PBON while DF3 is attached; reopens option (a)). SRC-DK1 is restated (ADR-0055 A2).

## Gaps (unsourced, stated)

- The sense lines' value with two drives selected [INF: AND].
- DKRD and INDEX with two selected [CONV, D5].
- Whether DRESB clears an external drive's change latch.
- The identification stream after bit 32 (moot for $FFFF FFFF).
- That all three selects reach the A500's DB23 [INF; node00FB "Not all select lines may be implemented"].
- That the first external drive is always DF1 [INF from node0110].
- The real polling rate of trackdisk.
- What Kickstart 1.3 does with two drives selected.
- The board's cost.

## Questions for Francesco

- **Ratification of this ADR**, and **the confirmation of D-PBON (b) with its restated consequences** (D4.6; review B2-2, C2-9), both on the Italian ratification sheet docs/gate2/ratifica.md, which presents D-PBON again in full neutral form. G1, M1, M3, M4 are this text's premises; M2 is the session's.

## Revision log

- revision 1, 2026-11-24: drafted at R0570's Gate 1 from the Gate 0 record and his answers.
- revision 3.1, 2026-11-24: the mechanical check of draft 3 (PASS WITH CONDITIONS; docs/gate2/mechanical_check_3.md): C3-1 (D4.6: the drive calls end_run), C3-3 (the ratification sheet and risposte.md), C3-4 (Context 3: an ungraded and wrong parenthetical deleted), N3-1, N3-3 (consequence (1) reworded), N3-4 (D7.3) (docs/gate2/response_3.md).
- revision 3, 2026-11-24: Gate 2 attempt 2 (narrow, BLOCKED) reworked: B2-1 (D4.7: the refusal's cite, site A's loud path), B2-2 (D4.6: end_run at a DF3 boundary with SEL3* high; the consequences declared), C2-1 (D3.2: the differential method by citation), C2-2 (Scope, D3.3, D3.4, D9: AM_EXT_DRIVES on every unit, PUBLIC on the host), C2-3 (D5.3), C2-4 (D4.6 readers), C2-5 (spec 12.7), C2-6 and C2-7 and N2-7 (Amends), C2-8 (D7), C2-9 (risposte.md verbatim; Questions; ratifica.md), N2-3, N2-4, N2-5, N2-10, N2-12 (docs/gate2/response_2.md).
- revision 2, 2026-11-24: RENUMBERED from ADR-0090 to ADR-0091 (ADR-0090 is R0568's, RATIFIED 2026-11-23; the coordinating session's finding; file renamed from adr_0090_draft.txt). Gate 2 attempt 1 (BLOCKED) reworked; D-PBON answered (b) by him and applied (D4.6; (a) moved to Alternatives): B-1 (D4.6 both options, his decision), B-2 (Context 3, D4.3 [INF], SRC-DK1), C-1 (D5.2-D5.3), C-2 (D6.3, D7), C-3 (D4.7), C-4 (D3.2), C-5 (D8), C-6 (Scope, D3.4, D9), C-7 (D4.4, Amends, Alternatives), C-8 (D1.3 (b)), C-9 (Questions), N-2, N-3, N-4, N-6, N-7, N-8, N-9, N-10, N-11 (docs/gate2/response_1.md).

## Amendment A1 (R0572; RATIFIED by Francesco 2026-11-25, "a: ratifico (Recommended)", revision 4; the draft is releases/R0572_External_Drives_Menu/docs/adr_0091_a1_draft.txt, placed at Gate 3) - the light's read-only machine entry, the option's computed default ON, the identity of OFF builds, spec 12.9 discharged

Status: RATIFIED by Francesco 2026-11-25, "a: ratifico (Recommended)" (docs/gate2/risposte.md), revision 4. Placed at Gate 3 of R0572; the dated notes of A1.6 are applied inline above.
appended to docs/adr/0091-external-drives-profile.md after its Revision log, and the dated notes of A1.6 are applied inline in the same commit.

- **Release:** R0572 *External Drives Menu* (External Drives P3; Roadmap v2.4 section 9B; EXTERNAL_DRIVES_MILESTONE_STATE.md). Companion text: ADR-0086 Amendment A3
  (docs/adr_0086_a3_draft.txt), which carries the menu, the light's drawing and the session's choices; this amendment is the MACHINE's and the OPTION's half.
- **Model in force:** Sonnet 5.5 (claude-sonnet-5-5) at Gate 1, and proposed for Gates 2-5 (Gate Model Policy rule 11: no genuinely new architecture, docs/gate0_research.md
  section 13); one read-only entry of an existing component is not new architecture. Gate 0 ran on Opus 5.5, a recorded rule-14 deviation.
- **Evidence:** docs/gate0_research.md (G0 n); docs/gate0/risposte.md (his D1-D7, 2026-11-25); specs/external_drives_menu.txt (spec n); ADR-0092 revision 2.1 on origin/r0571-gate0
  (ADR-0092 Dn).
- **Grades:** [PRIMARY] AHRM node and line; [REPO] file:line at main f7e2a83e or the branch named; [ARITH]; [INF] with its reason; [CONV] with its reason; [HYPOTHESIS] with its test.
- **Manifest 6.3:** this adds one read-only entry to an existing machine interface (no new component, no new state, no change to the clock or the barrier) and changes the
  default of a build option; it changes no hardware abstraction boundary, repository structure or development philosophy. Its text is his to ratify.

### A1 Context

1. **ADR-0091 D6.2** says: "The read of a drive's light state (motor latch, last_write_cck) is DEFERRED to P3, its consumer (review N-8)." [REPO: docs/adr/0091-external-drives-
   profile.md D6.2]. P3 is the first consumer: the F12 menu's light (ADR-0086 A3.8-A3.10).
2. **The rule for a driver's reads.** The machine's header says of medium_id: "A driver reads it here, never from the struct" (include/aminds/am_machine.h:745); the unit entries
   are legal between steps only (am_machine.h:753-756) [REPO]. guest.c's status line reads m->drive.motor from the struct (guest.c:1299-1300), a diagnostic that predates the rule's
   restatement [REPO]; this amendment does not rely on it.
3. **What exists.** The unit entries insert, eject, writes-quiet and medium-id (am_machine.h:750-766). writes-quiet already returns the drive's last_write_cck, but asks the
   chipset for its write state too (am_machine.c:1202-1227) [REPO]: the light needs neither the controller's pending test nor the medium's generation. The drive's fields: the motor
   latch (am_drive.h:166, set at the select's falling edge, am_drive.c:918-940) and `last_write_cck` (am_drive.h:236; stamped with `now` at each stored word, am_drive.c:619; zero
   after DRESB and KEPT by an eject, am_drive.c:767-791, :1236-1240) [REPO]. The machine's clock is timing.cck (am_timing.h; "colour clocks elapsed since reset"), and the drive's `now`
   is the bus's clock at its boundary (am_bus.c:243-270) [INF].
4. **The option.** D3.4: "The board option AMINDS_EXT_DRIVES (default OFF) ... no delivered image turns it on before P3" (docs/adr/0091-external-drives-profile.md D3.4), and its DATED
   CORRECTION of 2026-11-24 (his "b: spostarlo a P3 (Recommended)"): "P3 must edit main.c to switch the drives on in the shipped image, builds it there, and compares the hot loop's object
   code there." [REPO]. His M1 b: "dietro un'opzione spenta (Recommended)", off until P3 [REPO: Roadmap v2.4 section 9B; R0570's risposte_roadmap.md]. R0571 left the option OFF and refuses it with the
   menu until P3 (ADR-0092 D10.3, D7.5) [REPO].
5. **The default's precedent.** AMINDS_SMP_CORES's and AMINDS_DISK_MENU's defaults are COMPUTED once at the first configure, ON for the shipped configuration and OFF for the calibration
   image and the bench or research options; a build directory keeps the value it first computed (CMake caches options) (src/hal/rpi4/CMakeLists.txt:270-288, :320-326) [REPO]. The
   banner's tokens are frozen into AMINDS_IMAGE_CONFIG by the add_compile_definitions at :479-482; an option declared after it cannot add a token ("IT MUST SIT ABOVE the add_compile_definitions BELOW",
   :464-467); the option is declared at :838 today [REPO].
6. **His D7 a** (R0572, 2026-11-25): building with the option off after P3 gives today's image byte for byte; the new code stands behind the same option [REPO: docs/gate0/risposte.md].
7. **The hot loop.** R0570's spec 12.9 (an OBLIGATION, not a test): the object code of enter_one_cck (or the function GCC inlines it into) in the XD board build compared with the default
   build's, the difference explained; moved to P3 (above); ADR-0092 D9.3: "The obligation stays P3's, on the image P3 ships" [REPO].

### A1 Decision

**A1.1 The light entry (discharges D6.2's deferral).** Under AM_EXT_DRIVES, beside am_machine_disk_writes_quiet_unit (am_machine.h:761):

    typedef struct { uint8_t motor; uint64_t last_write_cck; uint64_t now_cck; } am_drive_light_t;       [spelling Gate 3's]
    am_status_t am_machine_drive_light_unit(const am_machine_t *machine, unsigned unit, am_drive_light_t *out);

- `motor` is the unit's am_drive_t.motor, 0 or 1; `last_write_cck` its am_drive_t.last_write_cck; `now_cck` the machine's master clock timing.cck. The drive's two fields are read through a
  one-line accessor in am_drive.c (as am_drive_writes_quiet reads them, am_drive.c:1245-1258), not by am_machine.c reaching into the struct's members.
- A NULL machine or `out`: AM_ERROR_INVALID_ARGUMENT. A machine not initialised: AM_ERROR_NOT_INITIALIZED. A unit above the profile's ext_drives: AM_ERROR_INVALID_ARGUMENT (D6.1's rule for every
  unit entry); unit 0 is DF0.
- It WRITES NOTHING, calls no model and no callback, and is not in the barrier hash (it has no state); it is legal between steps only, as every unit entry (am_machine.h:753-756). It is
  called once a field per connected unit, from the HAL driver's ks_menu_step, at the field boundary on core 0, only while the menu is open or inserting (ADR-0086 A3.8; spec 4.3, 6.2).
- Why an entry and not a read of the struct (the HAL's options): the rule of Context 2; one place that names the three facts; a host test of the entry on its own (spec 14.5 (a)).
  Why `now_cck` is returned with the others: the HAL must compare the drive's stamp with the machine's clock, and a driver reading timing.cck itself would be a second read of the struct
  (guest.c's status line does it; this entry does not require it).
- `now_cck` is the `now` with which the drive stamps `last_write_cck`: [REPO] the XD branch of the bus's boundary loop sets `uint64_t now = bus->timing->cck` (am_bus.c:232) and passes it to am_drive_word_boundary_ex (:255); the #else branch passes `bus->timing->cck` too (:271-272). [A rev 2 HYPOTHESIS, now REPO: blind review N-6.]

> **[Dated note 2026-11-25, Gate 3 of R0572, under A1.7 (A1-vi) and spec 9.4: the entries of A1.1 are TWO.]** The status-line field for the counters twosel and pbon_sel3 (R0570's C2-4) is read through a second read-only entry of the same kind, `am_status_t am_machine_xd_counters(const am_machine_t *machine, uint32_t *out_twosel, uint32_t *out_pbon_sel3)` (AM_EXT_DRIVES only; NULL arguments INVALID_ARGUMENT, a machine not initialised NOT_INITIALIZED; it writes nothing), so that guest.c reads no struct member for it (A1 Context 2). No other change to A1.

**A1.2 The option's default (D3.4's sentence and M1 b's "until P3"); [rev 4: NARROWED, blind review C-1; session choice (A1-i)].** AMINDS_EXT_DRIVES becomes a COMPUTED default, once, at the first configure, on the pattern of AMINDS_SMP_CORES's (src/hal/rpi4/CMakeLists.txt:270-288): ON only for the shipped configuration and the images that measure it, OFF for every research, bench and instrument option that SMP_CORES's own condition excludes. Spelled:

    set(_aminds_xd_default OFF)
    if(AMINDS_KICKSTART_ROM AND AMINDS_LAYOUT STREQUAL "default" AND NOT AMINDS_FLIP_CAL

> **[ADR-0097 (R0592), RATIFIED by Francesco 2026-12-15 ("a: ratifico (Recommended)"); placed 2026-12-15.]** On this computed default: the option AMINDS_KICKSTART_ROM is now a BOOLEAN (ADR-0097 D7, KS-4.3): "AMINDS_KICKSTART_ROM is set" still reads true with `-DAMINDS_KICKSTART_ROM=ON`, and the option still means "this is the Kickstart image"; it no longer takes a ROM path (a path is refused, KS-4.4), and no image embeds a ROM (the ROM is read from /aminds/ROM/Kickstart_A500.ROM on the card). The text above is not rewritten.
       AND NOT AMINDS_SMP_BARRIER AND NOT AMINDS_SMP_FAULT_TEST AND NOT AMINDS_SUBSTRATE_PROBE AND NOT AMINDS_ENGINE_PROFILE
       AND NOT AMINDS_VSYNC_ALIGN AND NOT AMINDS_CORES_K AND NOT AMINDS_CORES_FORCE_WAIT AND NOT AMINDS_NO_MUSIC
       AND NOT AMINDS_BRINGUP_STAGES AND NOT AMINDS_VSYNC_PROBE AND NOT AMINDS_USB_HOST)
        set(_aminds_xd_default ON)
    endif()

that is SMP_CORES's condition [REPO: :281-286] WITHOUT its terms AMINDS_SMP and AMINDS_BOARD_HASH, plus one deny term, AMINDS_USB_HOST. Why those differences: (1) AMINDS_BOARD_HASH is NOT a deny term, because the acceptance needs the board-hash image H with the drives (boot 4's DF1 profile is chosen from the card, Roadmap v2.4 section 9B) [INF]; every other bench option SMP_CORES excludes is excluded here, the same research and bench images, for the same reason (they are what they were). (2) AMINDS_SMP is not required: AM_EXT_DRIVES and AM_CORES are independent options (aminds_machine_xd and aminds_machine_cores_xd both exist, ADR-0091 D3.3) and R0571's size assertions cover both arms (ADR-0092 D9.2). (3) AMINDS_CORE0_PROBE is NOT a deny term (SMP_CORES's condition does not exclude it either): its image is "the shipped configuration plus the probe" (CMakeLists.txt:316), so it measures the shipped machine and must carry the drives like it. (4) AMINDS_USB_HOST is a deny term (A3.11): the combination with the drives is neither designed nor measured, and a computed ON would make Native USB's image recipes (R0568's build_s2b_r0568.sh and its identity) refuse at configure. (5) AMINDS_USB_PROBE (R0567) is NOT a deny term, on the same ground as (3): R0567's own refusal text says "the probe image is the shipped configuration plus the probe (ADR-0089 D2.2)" and that "the same boot shows the machine undisturbed" (CMakeLists.txt:817-818, R0567-1, and :820-821, R0567-2; MC-1) [REPO]: it measures the shipped machine's boot with the PCIe probe in front, so once the shipped machine carries the drives the probe image carries them too, or it would no longer be the shipped configuration plus the probe. It is not SUBSTRATE_PROBE or VSYNC_PROBE (instruments whose own images are not the shipped machine and which SMP_CORES excludes). Consequence: a recipe that must rebuild the historical S1/S1b probe image byte for byte passes -DAMINDS_EXT_DRIVES=OFF (the sweep of spec 9.3 finds them). The combination USB_PROBE with the drives has never been run: both add an init-time mailbox caller on core 0 (ADR-0089; ADR-0092 D3.5) and R0567 refuses the probe with the board-hash image (R0567-3, CMakeLists.txt:823) and with the core-0 probe (ADR-0089 D2.2) [REPO], neither of which this default changes; that the two callers' lists and the structure checks agree on one image is a [HYPOTHESIS], read at Gate 3 by tests/check_flip_mbox.sh on an image built with both. [CONV; if he refuses (A1-i): either make USB_PROBE a deny term (the probe image stays today's bytes; the shipped-plus-probe reading is lost) or leave the whole rule to the menu's wider one; see the sheet].
The option's declaration and the add_compile_definitions(AM_EXT_DRIVES=1) block move above the point where `_img_cfg` is frozen, so that the banner announces the drives (`ext-drives=on`, his R0570 N3-6 obligation) (A1-v). The board-hash image needs it ON for the reason of (1) [INF, from the acceptance's DF1 row]. An explicit `-DAMINDS_EXT_DRIVES=OFF` stays accepted and meaningful (A1.3). A build directory keeps the value it first computed: every image of the sitting is built in a fresh, named directory. R0571's configure refusal of the drives with the menu is lifted (ADR-0086 A3.11).

> **[Amended by ADR-0091 A2 (R0577), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); placed 2026-12-02; IMPLEMENTED and FROZEN 2026-12-02 (R0577).]** (A2.1, A2.2; SPEC DS-3.6; SPEC 18 row 5) The computed default has THIRTEEN terms: the deny term NOT AMINDS_USB_HOST is removed (the image carrying the host and the drives is planned by R0577 and read at its sitting, R-XD-USBXD, A2.4), and refusal R0572-1 (the explicit pair) is DELETED. Everything else of A1.2 stands. The text above is not removed.

**A1.3 The identity of OFF builds (his D7 a, LITERALLY; D3.2 restated) [rev 4: the file, not only the base build; blind review C-2].** His D7 a option reads "si può ricostruire l'immagine precedente dai sorgenti". It is delivered as written: after P3, the R0569 recipe, releases/R0569_Disk_Menu_Long_Names/tests/target/build_shipped_r0569.sh, run on R's commit (a `git archive` outside every work tree, SOURCE_DATE_EPOCH fixed, the configure line of that script) with `-DAMINDS_EXT_DRIVES=OFF` added, produces an F kernel8.img that is cmp-identical to kernel8-r0569-shipped.img (sha256 daf1645b552206406cac621abf6eec9b7b48480a770aab1a3cf9dda6dfbb8c0a), read in place in the delivery directory. [REPO: the same recipe found F cmp-identical to that file at R0568's Gate 3: releases/R0568_USB_Enumeration/docs/gate3_a2/identity_record_ef6613bc.txt:8, :21 (I1) and :38-39 on origin/r0568-gate0; R0570's and R0571's identities do the same.] The recipe's own configure line (name r0569-f, Wb13_1.adf, the Kickstart ROM by name) is what makes the build identity equal; Gate 3 adds the one flag in a new script of its own (tests/target/build_shipped_r0572_off.sh, derived from that recipe, the original untouched). The same test also builds H and the boot kernel from R with the option OFF and compares them cmp-identical with H and the boot kernel built from the base commit B by the same recipe, and the host's refexport and refexport_new compared after `objcopy --strip-debug -R .note.gnu.build-id`: D3.2's differential method (R0566, R0567, R0570, R0571: B and R each extracted into ONE fixed directory outside every repository, built into the same paths, SOURCE_DATE_EPOCH fixed), both sides with the option explicitly OFF because R's default is now computed. The old [CONV] ("rebuildable by the differential proof") is WITHDRAWN. If the file cannot be matched (a toolchain change, a ROM that is not the recorded one), the failure is recorded and the release returns to Gate 3 or 1: it is not weakened to the base build. D3.2's sentence "Without AM_EXT_DRIVES the machine's code is today's" stays and now covers the HAL as well; every line of this release that changes a unit's text is under `#ifdef AM_EXT_DRIVES`, with `#else` keeping today's text where a line is replaced (ADR-0086 A3.12).

> **[Amended by ADR-0091 A2 (R0577), RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)"); placed 2026-12-02; IMPLEMENTED and FROZEN 2026-12-02 (R0577).]** (A2.3; SPEC 18 row 5b) On a post-P6 tree `-DAMINDS_EXT_DRIVES=OFF` alone builds a drive-less USB image. A1.3's identity reads: "-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF is the base's drive-less UART image, byte for byte (T-ID: == B's -DAMINDS_EXT_DRIVES=OFF); the literal identity with kernel8-r0569-shipped.img ended at R0575 (ADR-0086 A5.8)". The frozen proof script (build_shipped_r0572_off.sh) is not edited. The text above is not removed.

**A1.4 Spec 12.9 and the hot loop are discharged on the image P3 ships.** R0572 builds F (the shipped recipe) with the option OFF and with the computed default (ON), the menu ON in both, by a NEW R0572 script, releases/R0572_External_Drives_Menu/tests/host/hotloop_r0572.sh (R0570's hotloop_r0570.sh and R0571's hotloop_r0571.sh method; R0571's script is not edited: ADR-0092 D9.3 has it build with -DAMINDS_DISK_MENU=OFF on both sides, which is not the shipped image), with the menu ON on both sides, and records the comparison of the per-colour-clock function's object code and its explanation in its Gate 3 record (R-XD-HOTLOOP). It reads
check_cck_structure.sh --verify on the ON image (expected DIFFERS [HYPOTHESIS], settled at Gate 3), and by ADR-0023 D-A3.8 item 4 the sitting carries a Spooky Town rule-L row: boot 1.
The board's size assertions (R0571's, ADR-0092 D9.2) and the .bss bound (D9.1) are R0571's and are used as ratified.

**A1.5 What does not change.** D1 (the Reference and the Oracle stay on DF0), D2 (the profile carries the count), D3.1-D3.3, D4 (four drives of one code, D4.6's PBON convention, D4.7), D5, D6.1 and D6.3
(the unit entries and the taps), D7 (the hash), D8 (the exporter), D9; the machine's stepping code; reference/ and the goldens; the host libraries aminds_machine_xd and aminds_machine_cores_xd.

**A1.6 Amends / Annotates** (dated notes at ratification):

| # | text | kind | the note |
|---|------|------|----------|
| 1 | D3.4: "default OFF"; "no delivered image turns it on before P3" | amendment | A1.2: the default is computed, ON for the shipped configuration at P3's freeze |
| 2 | D3.4's DATED CORRECTION (2026-11-24, "b: spostarlo a P3") | discharged | A1.4: the board build exists (main.c's assertions are R0571's), the hot loop is compared on the shipped image |
| 3 | D3.2 ("Without AM_EXT_DRIVES the machine's code is today's") | annotation | A1.3: and the HAL's; the proof builds both sides OFF explicitly |
| 4 | D6.2 ("DEFERRED to P3") | discharged | A1.1 |
| 5 | Consequences: "the new code is off in every default image until P3" | annotation | true until P3's freeze; after it the default images carry the drives |
| 6 | Acceptance obligation 6 (the hot loop, an obligation not a test) | discharged | A1.4 |
| 7 | Register rows R-XD-LIGHT, R-XD-BLINK | stand | declared in ADR-0086 A3.8, A3.10; no source for the write blink, the external drive's light a reading |
| - | ADR-0092 D9.3 ("The obligation stays P3's") | discharged | A1.4 |

**A1.7 The session's choices in this amendment** (each is on his ratification sheet with what changes if he refuses it) [rev 4, blind review C-8]:
- (A1-i) the narrow computed default of A1.2: SMP_CORES's research and bench deny terms plus USB_HOST; BOARD_HASH, CORE0_PROBE and USB_PROBE are NOT deny terms (the last two measure the shipped machine);
- (A1-ii) the board-hash image H carries the drives by default (INF, from the acceptance's DF1 row; without it boots 2 and 4 would need an explicit -DAMINDS_EXT_DRIVES=ON for H);
- (A1-iii) the light entry returns `now_cck` with the latch and the stamp (so the driver never reads timing.cck from the struct);
- (A1-iv) the hot loop (12.9) is compared OFF against ON on one tree, the shipped F recipe, not against the base commit B (the question 12.9 asks is what the switch does to the loop);
- (A1-v) the banner token `ext-drives=on` sits after `disk-menu=on` and before `disk=`, and the option's declaration moves above the `_img_cfg` freeze;
- (A1-vi) the status-line field for the twosel and pbon_sel3 counters (R0570's C2-4), spelled and read by Gate 3, with an added read entry by a dated note if one is needed;
- (A1-vii) the identity proof's form (A1.3): the R0569 recipe plus one flag in a new script of its own.

### A1 Alternatives considered

- **r2, the HAL reads m->ext[k].motor and m->timing.cck from the struct:** no machine change; against the rule of Context 2; two struct reads in a driver that today makes one (the governor's clock, ks_field).
- **Reuse am_machine_disk_writes_quiet_unit for last_write_cck and add a motor entry:** two calls and a chipset query per unit per field, the pending test and the generation unused; one entry is smaller.
- **A per-field stamp in the HAL** (no `now_cck`): misses writes made before F12 (ADR-0086 A3's alternatives).
- **The default ON for every Kickstart-ROM image but the calibration one** (revision 1-3; the menu's rule): would turn the drives on in the research and bench images (CORES_K, ENGINE_PROFILE, NO_MUSIC, the probes), which SMP_CORES's condition excludes so that they stay what they were; superseded by the narrower rule of A1.2 on the blind review's C-1. **An unconditional `option(... ON)`:** would also turn it on in the calibration image (no machine; refused with the ROM).
- **Leave the option OFF and switch it at a separate release** (R0542 then R0543): his M1 b, "off until P3", and the Roadmap's P3 row ("the shipped image switched") put the switch in this release; the sitting reads the switched image.
- **No identity promise for OFF (his D7 b):** not chosen.

### A1 Consequences

- One read-only entry in the machine's interface, under the option; no state, no hash, no change to the clock or the barrier.
- The shipped image carries the drives; its bytes change; the identity of OFF builds is proved, not claimed.
- The banner of every ON image gains `ext-drives=on`; captures of earlier images lack it by construction.
- Every release recipe that builds with the defaults and promises an earlier image is swept at Gate 3 (spec 9.3), as R0543 swept its own.

### A1 Acceptance obligations (host)

T-XD-LIGHT (a) the entry (values, refusals, writes nothing, two runs equal); the identity of OFF builds (spec 10.1) on F, H and the boot kernel; T-DEFAULT (the computed default, the banner token, the declaration order);
spec 12.9 and check_cck_structure.sh --verify read and explained; the Oracle at epsilon = 0 on the three titles with the DF0 profile on the XD build; R0570's and R0571's tests on the merged tree; the verify.

### A1 Register rows

R-XD-LIGHT and R-XD-BLINK stand (declared by ADR-0086 A3). R-XD-HOTLOOP closes at the freeze if boot 1 holds rule L and 12.9 is explained. R-XD-CFGOFF closes at the freeze (the shipped image reads drives.txt).

### A1 Questions for Francesco

None open beyond the ratification (docs/gate1/ratifica.txt).

### A1 Revision log

| item | disposition | where |
|---|---|---|
| revision 1, 2026-11-25 | Gate 1 draft from Gate 0 and his answers D1-D7 | superseded |
| revision 4, 2026-11-25 | blind Gate 2 attempt 1 (PASS WITH CONDITIONS C-1..C-9, N-1..N-8; docs/gate2/blind_review_1.md at 3c902b9d), every item disposed (docs/gate2/response_1.md): A1.2 narrowed (C-1), A1.3 delivers the file (C-2), A1.4 a new hot-loop script (C-9), now_cck REPO (N-6), session choices (A1-i...) (C-8) | A1.1-A1.4, Alternatives, A1.7 |

## Amendment A2 (R0577; RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)", draft 2b; the draft is releases/R0577_USB_Default_Switch/docs/adr_0091_a2_draft.txt, placed at Gate 3) - the drives' computed default loses its last deny term, NOT AMINDS_USB_HOST; refusal R0572-1 is deleted

Status: RATIFIED by Francesco 2026-12-01 ("a: ratifico (Recommended)", releases/R0577_USB_Default_Switch/docs/gate2/risposte.md); placed 2026-12-02 at R0577's Gate 3; IMPLEMENTED on the host at Gate 3 and FROZEN 2026-12-02 (R0577: his "a: congela e unisci (Recommended)", releases/R0577_USB_Default_Switch/docs/gate5/risposte.md); the sitting S3 PASS 2026-12-02 (docs/gate4/gate4_record.md). (2026-12-02: this said "NOT frozen (Gate 5)", true only until the freeze. Fixed, not worked around.) The text ratified is draft 2b (draft 2 of 2026-12-01 answered the blind Gate 2 attempt 1, docs/gate2/response_1.md, C-2 (c); the text fixes of drafts 2a and 2b are named below); placed from releases/R0577_USB_Default_Switch/docs/adr_0091_a2_draft.txt, unchanged below this status but for the draft's PROPOSED sentence and its two section words set as this file's headings; its paths docs/... and specs/... are the release folder's; the dated notes at A1.2 and A1.3 (SPEC section 18 rows 5, 5b) are applied inline above. "SPEC" = releases/R0577_USB_Default_Switch/specs/usb_default_switch.md revision 2.

Draft 2 changes A2.2 (the comment at :353), A2.3 (rewritten: draft 1 said A1.3 was untouched, which is false), AMENDS and CONSEQUENCES; draft 1 is in the git history (b588e276).

Draft 2a (2026-12-01, after the narrow re-review 2, C2-3; docs/gate2/response_2.md): A2.3's new label (with the :353 comment and the option's description at :361, both inside A2.3), CONSEQUENCES. (Draft 2b, N3-6: draft 2a's header
said "A2.2's comment"; A2.2 was not changed in 2a.)

Draft 2b (2026-12-01, after the narrow re-review 3, N3-5, N3-6; docs/gate2/response_3.md): A2.3 says what the SOURCE says (no "base", no "B"), CONSEQUENCES' last sentence.

Letter: A2 follows A1 (R0572), the last amendment of docs/adr/0091-external-drives-profile.md (the heading at line 200). Date: 2026-12-01. Release: R0577.

Model: draft 1 Sonnet 5.5, draft 2 Opus 5.5 (the Gate 2 author). No deviation. His decisions: his "a" of 2026-11-28 (the shipped image switches to USB), R0573's D2 a ("rinvio a P6": the pair is planned and read by P6).

### A2 Context
1. A1.2 made AMINDS_EXT_DRIVES's default COMPUTED: ON for the shipped configuration, with AMINDS_USB_HOST as the last of fourteen deny terms "(the host is refused with the drives until an image carrying both is planned, R-XD-USBXD)"; R0572-1 refuses the explicit pair (src/hal/rpi4/CMakeLists.txt:354-360, :893-895). Every USB image to date (R0573, R0574, R0576) was therefore drive-less.
2. P6's shipped image carries the host, so the deny term would take the drives off the shipped image ("o l'immagine di serie perderebbe i drive", R0573's D2 a). The pair was built in a scratch tree by removing R0572-1 and the term: it configures and builds, 1,132,396 bytes; the strict structure check of the pair against the RP2040 image PASSes; check_usb_worker.sh 23 [PASS]; check_rpi4_boot_image.sh 43 [PASS] (docs/gate1/host_probe/).

### A2 Decision

A2.1 The computed default of AMINDS_EXT_DRIVES has THIRTEEN terms: A1.2's fourteen without NOT AMINDS_USB_HOST. Everything else of A1.2 (the ordering above the freeze of `_img_cfg`, AMINDS_BOARD_HASH, AMINDS_CORE0_PROBE and AMINDS_USB_PROBE not being terms, the banner token, "a build directory keeps the value it first computed") stands. Its declaration may stay where it is (below the USB options: it no longer names the host; the R0572 check's "declared below USB_HOST's" rule is retired with the term).

A2.2 R0572-1 is DELETED (not amended): no combination is refused for being a pair. The sentence of A1.2's comment and of CMakeLists.txt:343-352 naming the host is brought to what it now says (SPEC 2 (d)).

A2.3 A1.3's IDENTITY STATEMENT IS AMENDED (draft 2, C-2 (c)). A1.3 says, and the comment at CMakeLists.txt:353 says, that with the option OFF the image is "today's, byte for byte" (R0569's, proved by build_shipped_r0572_off.sh with ONE
     flag, -DAMINDS_EXT_DRIVES=OFF). On a post-P6 tree that spelling builds a drive-less USB image: AMINDS_EXT_DRIVES is not a term of ADR-0090 A6's predicate S (a feature option of the shipped configuration, SPEC DS-3.2, DS-3.9), so the
     shipped image's other delta, the USB host, stays [PROBE response_1: `-DAMINDS_EXT_DRIVES=OFF` configures `R0568 usb host: ON`, `R0572 ext drives: OFF` on the draft-1 tree]. A1.3 then reads: "-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF
     is the base's drive-less UART image, byte for byte (T-ID: == B's -DAMINDS_EXT_DRIVES=OFF); the literal identity with kernel8-r0569-shipped.img ended at R0575 (ADR-0086 A5.8)" (draft 2a, C2-3: draft 2 called it "R0569's image",
     which has been false since R0575: ADR-0086 A5.8, docs/adr/0086-disk-menu.md:256 and :1012, "from R0575 an EXT=OFF build carries the frame and 78 columns"; R0575 gate5_freeze.txt:42-43), The SOURCE says less, in words that survive the
     freeze (draft 2b, N3-5): the comment at :353, "-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF is the UART image without the drives (ADR-0091 A2.3)"; the option's description at :361 ("OFF = today's image byte for byte"), "OFF = the
     image without the drives (with -DAMINDS_USB_HOST=OFF, the UART one: ADR-0091 A2.3)". "The base" here is R0577's: main 68bfb0a5, or the Gate 3 rebase named in R0577's gate3_record. The frozen proof script (build_shipped_r0572_off.sh) archives its own pinned commit and is not
     edited. Draft 1's "A1.3 is untouched" was wrong. The shipped configuration's identity moves with ADR-0090 A6.1.

A2.4 R-XD-USBXD: planned by this release and read by the sitting's boot 1 (the pair: Spooky Town with DF1 present, the F12 menu's DF1 tab, a swap into DF1 by the USB keyboard); closes with ADR-0086 A6's reading.

AMENDS: A1.2 (the term; "until an image carrying both is planned"); A1.3's identity statement (A2.3) and its cited script row `xd-with-usb-host|REFUSED` (retired by name in releases/R0572_External_Drives_Menu/tests/host/check_ext_drives_default.sh: DF1's
terms and DF2's two rows `usb-host` and `xd-with-usb-host`; DF3, the banner-order rule, passes unchanged: SPEC 7 item 3).

ALTERNATIVES: keep the term and make the shipped image drive-less (rejected: it removes a shipped feature on his word of R0572's freeze); keep R0572-1 with a new exemption (rejected: no image remains that it protects).

CONSEQUENCES: every typed -DAMINDS_USB_HOST=ON now also carries the drives; the research recipes of R0573-R0576 that meant "no drives" type -DAMINDS_EXT_DRIVES=OFF (SPEC DS-3.5); a recipe that means the drive-less UART image types
-DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF (A2.3); R0569's file itself is not rebuilt by any current tree (ADR-0086 A5.8): a reader who needs R0569's image uses the delivered file (draft 2b, N3-6: draft 2a said "the rollback is the file"; R0577's rollback is kernel8-r0575-shipped,
then kernel8-r0572-shipped). QUESTIONS FOR FRANCESCO: none.

REVISION LOG: draft 1, 2026-12-01 (Gate 1). Draft 2, 2026-12-01 (Gate 2 attempt 1, C-2 (c), C-4): A2.2's comment, A2.3 rewritten, AMENDS, CONSEQUENCES. Draft 2a, 2026-12-01 (narrow re-review 2, C2-3): A2.3's label. Draft 2b, 2026-12-01 (narrow re-review 3, N3-5, N3-6): A2.3's source wording, the header, CONSEQUENCES.
