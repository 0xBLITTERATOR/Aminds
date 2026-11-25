# CLAUDE.md, item 1, as it stood until 2026-11-25

This is the full text of CLAUDE.md's "Start here, every session" item 1 as it stood at `f7e2a83e` (main, 2026-11-24), moved here word for word on 2026-11-25 by Francesco's decision (`docs/process_improvements_2026-11-25.md`, Miglioramento 1: "a: sì, CLAUDE.md e file di stato (Recommended)"). Nothing in it was changed. CLAUDE.md now carries a short summary of the current state in its place; this file is history, not a resumption point.

---

1. Read the active persistent state file. **Currently THREE, side by side: `EXTERNAL_DRIVES_MILESTONE_STATE.md`** — the External Drives milestone of Roadmap v2.4 (approved by Francesco 2026-11-24, "a: approvo (Recommended)"), opened 2026-11-24 at Gate 0 beside SIMD Paths and Native USB Input with its own state file, in parallel now (his R3 a): DF1–DF3 as PAL machine profiles, DF0 alone by default, the others connected by a configuration on the SD card; the F12 menu's four tabs on F1–F4, each with a drive light (the motor; a write blink, our addition), menu-only; three releases, its first **R0570** (P1: the drives in the machine behind a build option off by default, host only; his G1 a, M1 b, M3 a, M4 a; **ADR-0091 RATIFIED 2026-11-24**, "a: sì, ratifico (Recommended)", and D-PBON confirmed, "b: confermo la convenzione (Recommended)", after blind Gate 2 attempts 1-2 BLOCKED and a mechanical check PASS WITH CONDITIONS, all applied) **FROZEN 2026-11-24**, his "a: congela e unisci (Recommended)", merged to `main`; the shipped image **unchanged, `kernel8-r0569-shipped.img`** (the option is off), no Reference change, no tag, zero sittings, nothing delivered; spec 12.9 (the hot loop on the XD board build) moved to P3 by his "b: spostarlo a P3 (Recommended)"; **next P2** (the drives on the board and the configuration), at Gate 0 (`releases/R0570_External_Drives_Profile/docs/gate5_freeze.md`) *(2026-11-24: this said R0570 was at Gate 3 next, true only until its Gates 3-4 and its freeze. Fixed, not worked around.)* *(2026-11-24: this said R0570 was at the end of Gate 0 with Gate 1 drafts for a blind Gate 2, true only until the reviews and his ratification. Fixed, not worked around.)*; R-DM-DRIVES closed into it. *(2026-11-24: this said TWO files side by side, true only until External Drives opened. Fixed, not worked around.)* **— and `NATIVE_USB_INPUT_MILESTONE_STATE.md`** — the Native USB Input milestone of Roadmap v2.3 (approved by Francesco 2026-11-22, "a: approvo (Recommended)"; to N1-N7, "a: tutte raccomandate (Recommended)"), opened 2026-11-22 at Gate 0 beside SIMD Paths with its own state file (the research's Q1 a, N1 a): the keyboard, the mouse and the joystick read by the Pi 4's own USB controller (the VL805 behind the BCM2711's PCIe), the HID decode on core 3, the same event stream as the RP2040's; the RP2040 the build-time default until P6's acceptance, then the rollback; no machine code; its first release **R0566** (P1: the source ruling, ADR-0034 A2, the portable units moved to `src/hal/usbhid/`; host only) **FROZEN 2026-11-23**, by the plan he approved with "ok avvia automaticamente e non chiedermi conferma" (2026-11-22), merged to `main`; ADR-0034 A2 and ADR-0088 RATIFIED 2026-11-22; no image byte changed (the shipped image stays `kernel8-r0565-shipped.img`, the RP2040 keeps `aminds_kbd-r0564.uf2`), zero sittings, nothing delivered; `check_cck_structure.sh`'s base moved to R0565's sat c3 image (`releases/R0566_USB_Sources_And_Move/docs/gate5_freeze.md`); **R0567** (P2, the board probe: PCIe, the VL805's firmware, the xHCI's first commands; ADR-0089 and its Amendment A1 RATIFIED 2026-11-23; sitting S1 FAILED 2026-11-23, S1b PASSED 2026-11-24, "desktop sì; puntatore sì") is **FROZEN 2026-11-24**, his "a: congela e unisci (Recommended)", merged to `main`; the shipped image **unchanged, `kernel8-r0569-shipped.img`**, no further boot, no tag, no Reference change (`releases/R0567_USB_Board_Probe/docs/gate5_freeze.md`); **next P3, R0568** (the enumeration on core 3), at Gate 3, ADR-0090 RATIFIED 2026-11-23 — **and `SIMD_PATHS_MILESTONE_STATE.md`** (below). *(2026-11-24: this said P2, R0567, was next at Gate 0, true only until R0567's Gates 0-5 and its freeze, and R0567 "not merged" below was true only until the same freeze. Fixed, not worked around.)* *(2026-11-23: this said R0566 was at Gate 0, true only until its Gates 1-4 and its freeze. Fixed, not worked around.)* *(2026-11-22: this said ONE, `SIMD_PATHS_MILESTONE_STATE.md`, true only until Native USB Input opened. Fixed, not worked around.)* *(2026-11-23: **R0569** (the Disk Menu's long names, R-DM-LONGNAME closed; ADR-0086 Amendment A2) is **FROZEN 2026-11-23**, his "a: congela e unisci (Recommended)", merged to `main`; the shipped image is now `kernel8-r0569-shipped.img`, `kernel8-r0565-shipped.img` the rollback; `check_cck_structure.sh`'s base unmoved (`releases/R0569_Disk_Menu_Long_Names/docs/gate5_freeze.md`). R0567 is not merged. Fixed, not worked around.)* **`DISK_MENU_MILESTONE_STATE.md` is closed history: Disk Menu CLOSED by Francesco 2026-11-21** ("a: chiudi (Recommended)", then "a: applica (Recommended)" to the closure audit: R-DM-COST and R-DM-STOPFRAME closed, 14 rows re-homed to SIMD Paths' register). *(2026-11-21: this said TWO files side by side, true only from 2026-11-16 until the closure. Fixed, not worked around.)* Disk Menu was the milestone of Roadmap v2.2, opened 2026-11-16 at Gate 0 (R0564, the F12
   menu choosing DF0's diskette; DF0 only, the machine running, a
   project-drawn font; **ADR-0086 RATIFIED 2026-11-17**, "R0564: ratifico; tutte a».", as received, every question (a); its Amendment A1 RATIFIED 2026-11-18; **R0564 FROZEN 2026-11-21**, his "a: congela e unisci (Recommended)", merged to `main`, the shipped image `kernel8-r0564-shipped.img`, the menu on by default (`releases/R0564_Disk_Menu/docs/gate5_freeze.md`); its sitting passed every row, the board Oracle on *Workbench 1.3* PASS, rule L held with the menu closed and open; the milestone CLOSED the same day) *(2026-11-21: this parenthesis said Gate 1 was next, then Gate 3 on Opus, true only until Gates 1-4 and the freeze. Fixed, not worked around.)* — **The active file, `SIMD_PATHS_MILESTONE_STATE.md`**, stays
   open (R0561 held; R-SPEED-SPOOKY CLOSED 2026-11-16, "ok chiusa spooky a ratio=100"; and **R0563**, opened 2026-11-16 by
   "2:a": *Eon*'s missing wolf head and lower bird flock, a Reference
   correction of convention H-7, the 68000 taking a self-raised interrupt
   before the next instruction; ADR-0023 A2 RATIFIED 2026-11-18 and Gate 3
   done on it, but its rule-L failure on *Spooky Town* at the joint sitting
   with R0564 sent it **back to Gate 1** by his "b: subito al Gate 1"
   (2026-11-21): **ADR-0023 Amendment A3 RATIFIED 2026-11-21** ("ratifico,
   tutte a (Recommended)", Q1-Q5 a; blind Gate 2 PASS WITH CONDITIONS
   C-1..C-8, applied); Gate 3 on it done, its *Spooky Town* boot failed rule L
   again, traced to the layout GCC gave the per-colour-clock function, and the
   addendum **D-A3.8** (`derive_ipl` keeps its pre-A2 text; RATIFIED
   2026-11-21, "a: ratifico (Recommended)") held rule L on the research boot
   x1; **R0563 FROZEN 2026-11-21**, his "a: congela e unisci (Recommended)",
   without a boot (the freeze commit rebuilds x1's image byte for byte),
   merged to `main`, tag `frozen-reference-r0563`, the shipped image
   `kernel8-r0563-shipped.img`
   (`releases/R0563_Eon_Interrupt_Sampling/docs/gate5_freeze.md`); *Eon* is
   closed; the stack `stack-r0563-r0564` is history; and **R0565**, the games,
   opened 2026-11-21 by his "ok vorrei che facessi un'unica release che
   corregge tutti i giochi.": seven model corrections A-G in both trees
   (ADR-0031 A3, ADR-0022 A2, ADR-0016 A1, ADR-0026 A3, ADR-0011 A1, ADR-0087
   new, ADR-0040 A1 / ADR-0025 A1; RATIFIED 2026-11-22 by his advance words),
   G making the non-interlaced fields 313 lines (49.92 Hz); D's clause in an
   equivalent text by the addendum **D-A3.1** (RATIFIED 2026-11-22, "a:
   ratifico (Recommended)") after boot 1 failed rule L at t = 10; its sitting
   passed every row (*Spooky Town* rule L in all 79 windows on c3, the board
   Oracle on *Workbench 1.3*, *Shinobi* with the real keyboard and joystick);
   **R0565 FROZEN 2026-11-22**, his "a: congela e unisci (Recommended)",
   without a further boot (the freeze commit rebuilds c3's image byte for
   byte), merged to `main`, tag `frozen-reference-r0565`, the shipped image
   `kernel8-r0565-shipped.img`
   (`releases/R0565_Games_Corrections/docs/gate5_freeze.md`))
   *(2026-11-22: this parenthesis ended at R0563, and R0565 was named nowhere
   in this item, true only until R0565's freeze. Fixed, not worked around.)*
   *(2026-11-21: this said Gate 3 on Opus was next, on `main` after R0564's
   freeze, true only until Gate 3, its sitting, D-A3.8 and the freeze. Fixed,
   not worked around.)*
   *(2026-11-21: this said A3 was PROPOSED with its Gate 2 to come, true only
   until his ratification. Fixed, not worked around.)* *(2026-11-21: this said R0563 was at
   Gate 0, true only until 2026-11-17. Fixed, not worked around.)*. Release numbers are one sequence
   across both. — The SIMD Paths milestone, the seventh of
   Roadmap v2.1 §9B, opened 2026-11-07 at Gate 0 when Francesco **CLOSED
   Components on Cores** (R0540–R0551; "Chiudo Components on Cores. Q1 sì; Q2 a;
   Q3 a; Q4 a; Q5 a; Q6 a; Q7 a; Q8 sì in blocco.", as received). Its objective:
   integer NEON in Denise's planar-to-pixel and palette and in Paula's mix and
   five-pole filter, the Oracle at epsilon = 0 by construction. **R0552** (its Gate 0, research) is FROZEN (2026-11-07): K1 read on *Spooky Town*, core 1 (Denise) late up to 114 % of a line, core 0 not (at most 87.5 %); R0545's
   candidates parked by his Q3 (R-BUS-LAZY); the BPU = 7 source record committed, its decision his. **R0553** (Denise's replay; ADR-0042 Amendment A1, the scalar pair: the sprite predicate extended plus the collision set-bit walk; RATIFIED 2026-11-08, "R0553 A1: ratifico") is **FROZEN 2026-11-08**, merged to `main`, the shipped image `kernel8-r0553-shipped.img`: on *Spooky Town* Denise is no longer over a line (0 of 70 windows, was 30 of 71), the board Oracle PASS on three titles; 19 windows still late (core 0 waiting on Denise), R-SPEED-SPOOKY open. **R0554** (sharp presentation, beside it: 1080p50 and `scaling_kernel=8`; ADR-0058 Amendment A4 RATIFIED 2026-11-08, "0554 A4: ratifico; R3 a.") is **FROZEN 2026-11-08**, merged to `main` after R0553: `src/hal/rpi4/config.txt` scans out at 1080p50 and asks the scaler for nearest-neighbour (undocumented option, R-SCALEK-UNSRC). **R0555** (Spooky Town in real time; ADR-0085 and its Amendment A1, Manifest v2.2) is **FROZEN 2026-11-14**, merged to `main`, the shipped image `kernel8-r0555-shipped.img` (his words "R0555: Q1 a, Q2 a; R0557 SOTA a"). v2.1's two waits are gone from the shipped machine. The board Oracle PASSES and the three titles are as usual. On *Spooky Town*, 3,213 late fields remain (R0556 had 9,892), so his goal "ok l'obiettivo è spooky a ratio=100 su ogni frame" is **not met**: core 0 is the limit at t = 30-45 and t = 120. R-SPEED-SPOOKY passes to **R0558** (opened 2026-11-14, Gate 0 next), with R0555-KSW. **R0556** (Spooky Town's missing pictures; ADR-0036 A4, ADR-0026/0037 A2) is FROZEN 2026-11-09, tag `frozen-reference-r0556`. Its board rows 2-6 were closed by R0555's sitting. **R0557** (Spooky Town's credits and skull columns; ADR-0028 Amendment A1, the first sprite control fetch at line 25 PAL and 20 NTSC, AHRM node0169) is **FROZEN 2026-11-14**, tag `frozen-reference-r0557`, merged to `main`, the shipped image `kernel8-r0557-shipped.img`. On the board the columns and the credits are whole ("SI") and *State of the Art*'s music and picture stay together ("si"); rows 3-6 were skipped ("le salto") and pass to R0558. **R0558** (core 0 on *Spooky Town*; ADR-0085 A2 and A3 S1, the instrument; rule L restated by "R0558: L1 c0, L2 5, A3 a" as `lead_min_us >= -5000` in every window) is **FROZEN 2026-11-15**, merged to `main`, shipped image unchanged (`kernel8-r0557-shipped.img`); its board map: core 0 never waits, its own work up to 103.8 % of a line at t = 40 and about 101 % in the credits; the board Oracle on *Workbench 1.3* PASS, R0557-BOARD closed. **R0559** (the lazy audio countdown, R-SPEED-SPOOKY, R-BUS-LAZY audio first; ADR-0041 Amendment A1, RATIFIED 2026-11-15, "R0559 A1: ratifico; ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b") and **R0562 A** (core 0's HAL share: ADR-0066 Amendment A2, the record digests only with a line attached, RATIFIED 2026-11-15, "R0562 A: ratifico"; ADR-0085 Amendment A4, the core-0 probe, RATIFIED 2026-11-15, "R0562 A4: ratifico e R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a") are **FROZEN 2026-11-16**, merged to `main` together as the verified stack, the shipped image `kernel8-r0559-shipped.img` (his choice, as received, "a: congela senza avvio (Recommended)"). The acceptance reading is the F1 research boot of 2026-11-15 (`872e33ac`), whose code the shipped machine is byte for byte *(2026-11-21: of R0559's shipped machine; since R0564's freeze the shipped image is `kernel8-r0564-shipped.img`. Fixed, not worked around.)* *(2026-11-21: and since R0563's freeze, the same day, it is `kernel8-r0563-shipped.img`. Fixed, not worked around.)* *(2026-11-22: and since R0565's freeze, `kernel8-r0565-shipped.img`. Fixed, not worked around.)*: on *Spooky Town* **rule L holds over all 75 windows** (worst -2,546 us at t = 315; t = 10 -1,810 us), `throttled` 0, "Non ho notato nessun rallentamento e nessun crepitio". His goal "ok l'obiettivo è spooky a ratio=100 su ogni frame" is therefore **met by rule L on the sat image**, and **CLOSED by him 2026-11-16** ("ok chiusa spooky a ratio=100"). R0559 shipped with two reworks after the stacked visit (P1, then F1: the t = 10 lateness was GCC splitting `aud_tick`'s channel loop; R-SPOOKY-T10 closed). B (the clean on core 2) is PARKED ("Q2 b"; the probe read 2,083 cycles a line; R-CLEAN-CORE2), C held as R-PRES-CORE3, R-STEP-GLUE and R-LA-OBS/R-LA-CLOCK are new register rows. **R0560** ENDED AT GATE 0 ("R0560: Q1 c; Q3 a; Q4 a"; R-BPL-CODEGEN carried). **Current: R0561** (the lazy CIA, ADR-0022 A1, RATIFIED 2026-11-15, "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"): Gate 3 done (`r0561-gate3`), **held, not merged, no board image, by his decision**; it needs a rebase onto the new `main` (it is built on the pre-F1 R0559, not stacked with R0562 A). *(2026-11-16: this sentence said F1 was in Gate 3 rework, a re-stack and one confirming boot were next, and the freeze documents were only prepared on `freeze-prep-r0559-r0562a`; he chose to freeze without a new boot (the stack is byte-identical to the image he sat), and both releases froze. Fixed, not worked around.)* *(2026-11-15: this sentence said R0559 Gate 3 was running, named `r0562-a-gate3`, said B was paused on the probe and the stacked visit was next, true only until the visit sat. Fixed, not worked around.)* *(2026-11-15: this sentence said Gate 3 was next and named neither R0560-R0562, true only until they opened. The dates of this day's work had been written as 2026-11-16, the session's error; corrected. Fixed, not worked around.)* *(2026-11-15: this sentence said Gate 0 was next, true only until the ratification. Fixed, not worked around.)* *(2026-11-15: this sentence said R0558's sitting was next, true only until its freeze. Fixed, not worked around.)*
   *(2026-11-09: this sentence said both releases were at Gate 0, true only until their ratifications. Fixed, not worked around.)* Its register: 107 rows carried; 7 re-homed to the
   Reference's residual register; G-GIC trigger-only (Q3 a).
   `COMPONENTS_ON_CORES_MILESTONE_STATE.md` is now **closed history**: Denise on
   core 1 and the flip on core 2 shipped by default, the tripwire met, the
   acceptance met (Oracle on host and board at epsilon = 0; speedup floor 1.044 on
   *Capricorn One*'s heavy phase, R0546 (b2), standing by Q2 a), the Reference
   corrected twice more (R0549, R0551), the GIC still undelivered.
   *(Components on Cores, before its closure: the Components on Cores
   milestone, the sixth of Roadmap v2.1 §9B, opened 2026-10-10 at Gate 0 when
   Francesco **CLOSED SMP Substrate** (R0533–R0539; "Chiudo SMP Substrate", as
   received). Its file opens with the **tripwire** (R-GNG-TRIPWIRE, ADR-0077 D4):
   on the first release that puts Denise's replay on a core, the heaviest phase
   must read `T <= 96,450` cycles with `throttled` = 0, or the milestone returns
   to Francesco. **R0540** (Cores Allocation) is FROZEN (2026-10-11): ADR-0079
   RATIFIED, the Reference measured on the board (the shipped machine runs at
   about 0.80 of its speed where both are exact; nothing judged); **R0541**
   (Denise on core 1, host half) is FROZEN (2026-10-11): ADR-0080 RATIFIED, the
   cores schedule built behind `AM_CORES` (default images byte-identical),
   proved on the host, Oracle at epsilon = 0; **R0542**
   (Denise on core 1, board half) is FROZEN (2026-10-13): ADR-0081 and its
   Amendment A1 RATIFIED, sittings (b) and (c) both PASSED (R-GNG-TRIPWIRE
   met, closed; R-Q3-RETURN did not fire), merged to `main` at its freeze on
   Francesco's decision of 2026-10-13 ("R0542: unisci a main al congelamento e
   accendi i core di default"); `AMINDS_SMP_CORES` stayed OFF by default at R0542. **R0543**
   (the cores default flip; his request, received; separate release confirmed by
   him: "R0543: sì, accensione come release separata.") is FROZEN (2026-10-15):
   ADR-0082 RATIFIED, the board sitting read **TIER 1** on the three titles with
   his statement ("tearing uguale a prima, nessun peggioramento": the tearing is
   the pre-existing R0510-B, not a regression), the write test PASS after a
   wrong-disk invalid boot pair was repeated, the Oracle with cores at epsilon = 0;
   **`AMINDS_SMP_CORES` is now ON by default for the shipped image** (the Kickstart
   image with the substrate on and no research option; the bench variants and every
   other image stay as they were; `-DAMINDS_SMP_CORES=OFF` reproduces the pre-flip
   image), merged to `main` at the freeze (ADR-0082 D3). **R0544**
   (Cores Acceptance) is FROZEN (2026-10-15): ADR-0083 RATIFIED by "R0544 A-Q1: A1 a;
   A2 a; A3 a; A4 b; A5 sì in blocco.", its tools built (the speedup reading with
   its second reader, the board-Oracle verdict, the H-image recipe), and **its
   acceptance sittings deferred to R0546's final image (A4 b)**: it has no sitting
   of its own. **R0546** (presentation's flip on a free core, R0510-B reopened by his
   words; ADR-0084 RATIFIED 2026-10-15) is FROZEN (2026-10-31): sitting (b2) read
   row 10, PASS, with his statement (tearing "sparito" on the three titles, picture and
   sound as usual, no stutter, no lag), and it is the milestone's acceptance reading
   (board Oracle PASS, speedup UNAMBIGUOUS); **`AMINDS_FLIP_CORE` and `AMINDS_FLIP_CUT`
   are now ON by default for the shipped image** (`-DAMINDS_FLIP_CORE=OFF` reproduced
   R0543's image byte for byte until R0550 ended that promise, its D2 a), the diagnostic options removed, merged to `main` at
   the freeze (ADR-0084 D8.5); R0510-B and C-PRES-MIX closed. **R0549** (the Reference correction
   for R-BL-IDLE, R0507's rule 1 alone; ADR-0036 Amendment A3 RATIFIED 2026-11-01) is
   FROZEN (2026-11-01): his board sitting read clean (board Oracle PASS; "fantasmi: no";
   the music ends with the dancer; the write test not done, "test scrittura no"), tag
   `frozen-reference-r0549`, merged to `main`, the shipped image
   `kernel8-r0549-shipped.img` in the delivery directory; R-SOTA-MUSIC-END closed,
   R-BL-IDLE's rule-1 half closed (rule 2 held). **R0548** (level 2 of the B1-HANG fix) was **not opened
   as a release** by his decision of 2026-11-01 ("R0548 Q0: a; boot tastiera alla prossima
   seduta sì"): carried as R-HOOK-L2, the keyboard boot as R-KBD-SOTA (next sitting).
   **R0550** (the presented area widened, R-CAPRI-LEFTCOL; ADR-0058 Amendment A3 RATIFIED
   2026-11-02) and **R0551** (R-CAPRI-LINE's dash removed: the scroll as a delayed load,
   ADR-0037 Amendment A1 RATIFIED 2026-11-02, a Reference correction) are FROZEN
   (2026-11-07), read together at one joint board visit (2026-11-05 to 2026-11-07): set 1
   PASS (board Oracle PASS; "r2: non lineetta"), set 2 PASS (672 x 512 presented; the "p"
   whole; State of the Art's border "non si distingue", counted by his decision R0550
   Q-BORDO, Amendment B1); tag `frozen-reference-r0551`, merged to `main` from
   `r0550-r0551-int`, the shipped image `kernel8-r0551-shipped.img` in the delivery
   directory; R-CAPRI-LINE closed, R-CAPRI-LEFTCOL's horizontal half closed, R-KBD-SOTA
   read (no loss seen with the mouse moved); **the "`-DAMINDS_FLIP_CORE=OFF` reproduces
   R0543's image" promise has ended** (R0550 D2 a). Its closure audit was proposed and
   applied on 2026-11-07.)*
   *(R0550 and R0551's freeze, 2026-11-07: this sentence named R0550, R0551 and then the
   closure audit as next, and said R-CAPRI-LINE awaited his decision, true only until
   2026-11-01 for the latter and until the freeze for the former. Fixed, not worked around.)*
   *(R0549's freeze, 2026-11-01: this sentence said the closure audit proposal was next
   and R0547 awaited his questions, true only until R0549 opened and froze. Fixed, not
   worked around.)*
   *(R0546's freeze, 2026-10-31: this sentence said Gate 3 part A of R0546 was next, true only until 2026-10-15; it was not brought up to date through Gate 3, Gate 4 and the freeze. Fixed, not worked around.)*
   *(R0546's ratification, 2026-10-15: this sentence said R0546 was the current release with the acceptance sittings and named no ADR state, true only until Francesco ratified ADR-0084. Fixed, not worked around.)*
   *(R0544's freeze, 2026-10-15: this sentence said R0544 was the next release with its questions awaiting his answers, true only until its freeze. Fixed, not worked around. R0542's freeze, 2026-10-13: this sentence said R0542 was at A1's Gate 3, true only until its freeze. R0540's ratification, 2026-10-11: this sentence said "at
   Gate 0, not opened", true only until 2026-10-10. R0541's freeze, 2026-10-11:
   it said R0541 was "Gate 3 next", true only until its freeze. R0542's
   ratification, 2026-10-12: it said R0542 was "at Gate 0", true only until
   2026-10-12. A1's ratification, 2026-10-12: it said "Gate 3 part A next",
   true only until Part A. Fixed, not worked around.)*
   `SMP_SUBSTRATE_MILESTONE_STATE.md` is now closed history: the substrate
   shipped in the default image (cores 1–3 released, FP/SIMD on every core,
   tier 1 on the board), the barrier measured (~0.3 µs round trip), the profile
   taken (Denise 36–44 % of the board's line) and **the go decided 2026-10-10**
   ("Go per SMP Substrate", ADR-0077); the GIC, the one Roadmap promise not
   delivered, was deferred to Components on Cores; its closure audit placed 79
   rows (plus G-GIC) in the new register, re-homed R-PIN-STALE to the Reference's
   residual register and closed R-FLIP-STALEDIR and R-BAR-PAULA.
   *(Before it: SMP Substrate, the fifth milestone, opened 2026-10-08 at Gate 0
   when Francesco **CLOSED Independent Components** (R0523–R0532) and ruled on
   its sources: `docs/adr/0073-smp-substrate-sources.md`.)*
   `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md` is now closed history; its
   closure audit placed its open rows into SMP Substrate's register (and re-homed two
   to the Reference's residual register, `PLATFORM_INPUT_MILESTONE_STATE.md`).
   *(Independent Components, before its closure: the fourth milestone, opened
   2026-10-04 at Gate 0 when Francesco **CLOSED the Scanline Skeleton**
   (R0516–R0522; R0522's board sitting compared the board with the host run
   equal over 17,702 fields); the Skeleton's file is closed history too.)*
   *(The Skeleton, before its closure:* opened 2026-10-01 at Gate 0
   after the Perceptual Oracle milestone met its acceptance
   (`PERCEPTUAL_ORACLE_MILESTONE_STATE.md`, R0513–R0515). **Both the
   Frozen Reference and the Perceptual Oracle milestones were CLOSED by
   Francesco on 2026-10-02**; their files are closed history, their open
   rows carried into the Skeleton's register.)* **Manifest v2.0 carries
   Erratum E1 (2026-10-02, §17.3)**, ratified the same day.
   `FROZEN_REFERENCE_MILESTONE_STATE.md` (opened 2026-09-29) is **closed
   history** (closed by Francesco 2026-10-02, its own line 3); its open rows
   were carried into the Skeleton's register and from there into the active
   one. *(R0532's closure audit, 2026-10-08: this bullet said the file "stays
   open beside it on three items" — R0510, R0472, R-WB1 — contradicting the
   sentence above and the file itself. R0472 froze 2026-10-03; R-WB1's hang
   was closed by R0530 on the host and on the board; R0510 stays parked for
   Components on Cores. Fixed, not worked around.)* The Reference is named
   (`8aa205e5`, tag `frozen-reference`, tree `reference/`) and **corrected
   eight times** by the ratified base-plus-patch procedure (ADR-0023 A1,
   `reference/corrections/`): **R0530** on 2026-10-06 (tag
   `frozen-reference-r0530`), **R0531** on 2026-10-08 (ADR-0061 A2, tag
   `frozen-reference-r0531`), **R0549** on 2026-11-01 (ADR-0036 A3, tag
   `frozen-reference-r0549`) **R0551** on 2026-11-07 (ADR-0037 A1, tag
   `frozen-reference-r0551`) **R0556** on 2026-11-09 (ADR-0036 A4, ADR-0026 A2, ADR-0037 A2, tag
   `frozen-reference-r0556`), **R0557** on 2026-11-14 (ADR-0028 A1, tag
   `frozen-reference-r0557`), **R0563** on 2026-11-21 (ADR-0023 A2, tag
   `frozen-reference-r0563`) and **R0565** on 2026-11-22 (ADR-0031 A3,
   ADR-0022 A2, ADR-0016 A1, ADR-0026 A3, ADR-0011 A1, ADR-0087, ADR-0040 A1 /
   ADR-0025 A1, tag `frozen-reference-r0565`) *(2026-11-21: this said six
   times, ending at R0557, true only until R0563's freeze. Fixed, not worked
   around.)* *(2026-11-22: this said seven times, ending at R0563, true only
   until R0565's freeze. Fixed, not worked around.)*. Its residual register is
   `PLATFORM_INPUT_MILESTONE_STATE.md`'s. `PLATFORM_INPUT_MILESTONE_STATE.md` (closed 2026-09-29 into
   this milestone; **its register is now the Reference's residual
   register**, re-homed in place by R0502 — owners and triggers stand),
   `PLATFORM_OUTPUT_MILESTONE_STATE.md` (closed 2026-09-13),
   `HISTORICAL_BOOT_MILESTONE_STATE.md` (closed 2026-09-12),
   `CUSTOM_CHIPSET_MILESTONE_STATE.md` (closed 2026-09-10),
   `CORRECTNESS_CAMPAIGN_STATE.md`,
   `MEMORY_SYSTEM_MILESTONE_STATE.md`,
   `MACHINE_TIMING_MILESTONE_STATE.md` and `CPU_MILESTONE_STATE.md`
   are closed history kept for precedent (the campaign file also holds
   the full text of the live register the milestone files index).
   *Update this line when the active state file changes.*
   **The Deterministic Temporal Parallelism research track, which ran
   beside the active milestone from 2026-09-22, CLOSED 2026-09-24**:
   `DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md` is now closed history,
   not a resumption point. All nine releases A–I (R0485–R0487, R0490–R0494,
   R0499) are frozen. Its result: **the Amiga 500's temporal structure
   does not contain a multicore architecture**, and the research
   **recommends Gate B** — carry the temporal-ownership analysis forward,
   do not pursue multicore execution — for Francesco's approval. No
   `src/` change, no ADR, no Roadmap edit were made, per the track's own
   terms — and **the V0.2 Roadmap session was held the same day, so
   nothing is owed**: Francesco decided **no new Roadmap milestone**, the
   follow-on work becomes **releases inside the existing Historical
   Validation milestone**, and the 100 %-fixed benchmark **stands
   unchanged** with further optimisations evaluated against it.
   **The Roadmap was therefore not edited then; v1.5 remained current until v2.0 on 2026-09-29.** Its
   brief stays at `docs/research/dtp/00_brief.md`; its one live item,
   **R0499-OQ1**, was carried into the active milestone's register.
