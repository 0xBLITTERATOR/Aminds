# CLAUDE.md — Aminds

Project memory, auto-loaded at the start of every session in this
repository. This file bootstraps and guards; it does not restate the
Manifest. Where this file and the Manifest, Roadmap, or active
milestone state file disagree, they win (Manifest §11.1) — fix this
file, don't work around it.

## What this project is

Aminds is a virtual Amiga platform designed for the ARM64 bare-metal
platform family, with Raspberry Pi 4 as the reference target platform,
created to preserve the original computer experience through accurate
hardware modeling, disciplined engineering and historical software
compatibility (Manifest §2.8). **From Manifest v2.0 (ratified
2026-09-29) and v2.1 (ratified 2026-10-02)** the machine is executed at the
**scanline** across processes: one **bus process** runs the Frozen
Reference's colour-clock loop whole inside the line (the 68000, the Copper,
the Blitter, Agnus's arbitration, the audio and disk DMA, the drive, the
serial port, the CIAs), and Denise (one line behind), Paula's output, the
HAL-side models' host-facing halves and presentation are line-granular
processes resynchronised at a barrier once per line (§17.2, §17.3, §4.4);
the cycle-exact machine the v1.x milestones built is kept whole as the
**Frozen Reference** (§2.3.1), the instrument the new machine is measured
against through the **Perceptual Oracle** (§17.8) — exactly, ε = 0 — on the
acceptance set *State of the Art*, *Capricorn One*, *Workbench
1.3*.

Current Roadmap scope (§12): historical reconstruction of the Amiga 500
OCS architecture on Raspberry Pi 4 only. ECS, AGA, Amiga 1200/4000, RTG,
PPC and other ARM64 platforms are explicitly out of scope until a future
Roadmap revision opens them.

## Start here, every session

Before any release work on this repository:

1. Read the active persistent state file. **Currently THREE, side by side: `EXTERNAL_DRIVES_MILESTONE_STATE.md`** — the External Drives milestone of Roadmap v2.4 (approved by Francesco 2026-11-24, "a: approvo (Recommended)"), opened 2026-11-24 at Gate 0 beside SIMD Paths and Native USB Input with its own state file, in parallel now (his R3 a): DF1–DF3 as PAL machine profiles, DF0 alone by default, the others connected by a configuration on the SD card; the F12 menu's four tabs on F1–F4, each with a drive light (the motor; a write blink, our addition), menu-only; three releases, its first **R0570** (P1: the drives in the machine behind a build option off by default, host only; his G1 a, M1 b, M3 a, M4 a; **ADR-0091 RATIFIED 2026-11-24**, "a: sì, ratifico (Recommended)", and D-PBON confirmed, "b: confermo la convenzione (Recommended)", after blind Gate 2 attempts 1-2 BLOCKED and a mechanical check PASS WITH CONDITIONS, all applied) **FROZEN 2026-11-24**, his "a: congela e unisci (Recommended)", merged to `main`; the shipped image **unchanged, `kernel8-r0569-shipped.img`** (the option is off), no Reference change, no tag, zero sittings, nothing delivered; spec 12.9 (the hot loop on the XD board build) moved to P3 by his "b: spostarlo a P3 (Recommended)"; **next P2** (the drives on the board and the configuration), at Gate 0 (`releases/R0570_External_Drives_Profile/docs/gate5_freeze.txt`) *(2026-11-24: this said R0570 was at Gate 3 next, true only until its Gates 3-4 and its freeze. Fixed, not worked around.)* *(2026-11-24: this said R0570 was at the end of Gate 0 with Gate 1 drafts for a blind Gate 2, true only until the reviews and his ratification. Fixed, not worked around.)*; R-DM-DRIVES closed into it. *(2026-11-24: this said TWO files side by side, true only until External Drives opened. Fixed, not worked around.)* **— and `NATIVE_USB_INPUT_MILESTONE_STATE.md`** — the Native USB Input milestone of Roadmap v2.3 (approved by Francesco 2026-11-22, "a: approvo (Recommended)"; to N1-N7, "a: tutte raccomandate (Recommended)"), opened 2026-11-22 at Gate 0 beside SIMD Paths with its own state file (the research's Q1 a, N1 a): the keyboard, the mouse and the joystick read by the Pi 4's own USB controller (the VL805 behind the BCM2711's PCIe), the HID decode on core 3, the same event stream as the RP2040's; the RP2040 the build-time default until P6's acceptance, then the rollback; no machine code; its first release **R0566** (P1: the source ruling, ADR-0034 A2, the portable units moved to `src/hal/usbhid/`; host only) **FROZEN 2026-11-23**, by the plan he approved with "ok avvia automaticamente e non chiedermi conferma" (2026-11-22), merged to `main`; ADR-0034 A2 and ADR-0088 RATIFIED 2026-11-22; no image byte changed (the shipped image stays `kernel8-r0565-shipped.img`, the RP2040 keeps `aminds_kbd-r0564.uf2`), zero sittings, nothing delivered; `check_cck_structure.sh`'s base moved to R0565's sat c3 image (`releases/R0566_USB_Sources_And_Move/docs/gate5_freeze.md`); **R0567** (P2, the board probe: PCIe, the VL805's firmware, the xHCI's first commands; ADR-0089 and its Amendment A1 RATIFIED 2026-11-23; sitting S1 FAILED 2026-11-23, S1b PASSED 2026-11-24, "desktop sì; puntatore sì") is **FROZEN 2026-11-24**, his "a: congela e unisci (Recommended)", merged to `main`; the shipped image **unchanged, `kernel8-r0569-shipped.img`**, no further boot, no tag, no Reference change (`releases/R0567_USB_Board_Probe/docs/gate5_freeze.md`); **next P3, R0568** (the enumeration on core 3), at Gate 3, ADR-0090 RATIFIED 2026-11-23 — **and `SIMD_PATHS_MILESTONE_STATE.md`** (below). *(2026-11-24: this said P2, R0567, was next at Gate 0, true only until R0567's Gates 0-5 and its freeze, and R0567 "not merged" below was true only until the same freeze. Fixed, not worked around.)* *(2026-11-23: this said R0566 was at Gate 0, true only until its Gates 1-4 and its freeze. Fixed, not worked around.)* *(2026-11-22: this said ONE, `SIMD_PATHS_MILESTONE_STATE.md`, true only until Native USB Input opened. Fixed, not worked around.)* *(2026-11-23: **R0569** (the Disk Menu's long names, R-DM-LONGNAME closed; ADR-0086 Amendment A2) is **FROZEN 2026-11-23**, his "a: congela e unisci (Recommended)", merged to `main`; the shipped image is now `kernel8-r0569-shipped.img`, `kernel8-r0565-shipped.img` the rollback; `check_cck_structure.sh`'s base unmoved (`releases/R0569_Disk_Menu_Long_Names/docs/gate5_freeze.md`). R0567 is not merged. Fixed, not worked around.)* **`DISK_MENU_MILESTONE_STATE.md` is closed history: Disk Menu CLOSED by Francesco 2026-11-21** ("a: chiudi (Recommended)", then "a: applica (Recommended)" to the closure audit: R-DM-COST and R-DM-STOPFRAME closed, 14 rows re-homed to SIMD Paths' register). *(2026-11-21: this said TWO files side by side, true only from 2026-11-16 until the closure. Fixed, not worked around.)* Disk Menu was the milestone of Roadmap v2.2, opened 2026-11-16 at Gate 0 (R0564, the F12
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
2. That file's own opening section names everything else to read
   (Manifest, Roadmap, ADRs, `CONCURRENT_RELEASE_PROTOCOL.md`) and how
   to resume. Follow it.
3. This repository operates under Francesco's standing COMPREHENSIVE
   AUTONOMY grant: once oriented, resume work without stopping to ask
   for confirmation between releases.

**The one named exception, with no exceptions of its own: actual
Bare-Metal Target Validation on physical Raspberry Pi 4 hardware is
performed by Francesco alone. Never attempt it, never simulate having
done it, and stop and hand off cleanly when a release reaches that
step.**

This bootstrap covers release work in general, whatever the active
state file names. *(R0400: it used to say "CPU Architecture milestone
release work"; that milestone closed at R0324.)* A
one-off question, exploratory Research (Roadmap §6 — no Gates, no
Freeze, may be discarded), or anything clearly outside the release flow
can be answered directly, without invoking the full chain above.

## Non-negotiables

These hold even under a compacted or partial context — they are the
backstop for when the full Manifest isn't in front of you mid-session.

- **Architecture before implementation** (§4.1): specification and
  design precede code, always.
- **No Magic** (§7.2): every behavior traces to a documented reason. No
  hidden compatibility hacks, no unexplained constants.
- **No Fabricated Knowledge** (§6.4): uncertain hardware behavior is
  investigated against the Authorized Technical Ground Truth (§4.3.1 —
  Amiga Hardware Reference Manual, ROM Kernel Reference Manuals,
  MC68000 Programmer's Reference Manual), never guessed.
- **Smallest Correct Change** (§6.5): no incidental refactoring inside
  a feature release.
- **Priority order when solutions conflict** (§7.3, v2.0): Historical
  Fidelity → Architectural Correctness → **Performance** →
  Maintainability → Reproducibility → Development Convenience — and
  above the whole order, never traded, **scanline determinism** (§4.4).
  *(v1.x had Performance fifth; Francesco ratified the change
  2026-09-29.)*
- **Authority order while a release is open** (§11.1): Manifest →
  Active Release Document → Approved Specifications → Acceptance Tests
  → Existing Implementation. Code never overrides an approved spec.
- **Architectural Authority** (§6.3): core architecture, repository
  structure, development philosophy, and HAL boundaries are never
  modified unilaterally. Propose, explain impact and alternatives, wait
  for approval.
- **Final authority** over architecture, Manifest content, and release
  approval rests with Francesco, always (Preface, *Human and AI
  Collaboration*).

## Where things live

- `Aminds_Development_Manifest_v2.2.md` — normative. **RATIFIED 2026-11-09**
  ("R0555: Q1 a, Q2 a, Q3 a, Q4 a, Q5 a, Q6 a"; `docs/manifest_v2_2_covering_note.md` is its decision record):
  v2.1's machine with Denise allowed up to the record queue's depth behind
  the bus process (no step-boundary or field-end wait), collision bits
  entering `CLXDAT` at a read (the one cross-core wait inside a line), the
  sinks fed later in the same order. The shipped machine runs it from R0555's
  freeze (2026-11-14).
- `Aminds_Development_Manifest_v2.1.md` — history from 2026-11-09. **RATIFIED 2026-10-02**
  (`docs/manifest_v2_1_covering_note.md` is its decision record): one **bus
  process** — the 68000, the Copper, the Blitter, Agnus's arbitration, the
  audio and disk DMA, the drive, the serial port, the CIAs — runs the
  Frozen Reference's loop whole inside the line; Denise (one line behind),
  Paula's output, the HAL-side models' host-facing halves and presentation
  are the line-granular processes; ε = 0.
- `Aminds_Development_Manifest_v2.0.md` — history: the constitution
  **ratified 2026-09-29** (`docs/manifest_v2_0_covering_note.md` is its
  decision record). v1.3 governed until that day and is the Manifest the
  Frozen Reference was built under.
- `Aminds_Strategic_Roadmap_v2.4.md` — non-normative. **Current since
  2026-11-24** (approved by Francesco, "a: approvo (Recommended)";
  `docs/roadmap_v2_4_covering_note.md`): v2.3 plus one milestone,
  **External Drives** (DF1–DF3 as PAL machine profiles, DF0 alone by
  default, the others connected by a configuration on the SD card; the F12
  menu's four tabs on F1–F4 with a drive light each, menu-only), opened
  2026-11-24 beside SIMD Paths and Native USB Input with its own state file,
  in parallel now (his R3 a); no Manifest change (R0570's G1 a).
- `Aminds_Strategic_Roadmap_v2.3.md` — history from 2026-11-24. **Current from
  2026-11-22 to 2026-11-24** (approved by Francesco, "a: approvo (Recommended)"; to the
  points N1-N7, "a: tutte raccomandate (Recommended)";
  `docs/roadmap_v2_3_covering_note.md`): v2.2 plus one milestone, **Native
  USB Input** (keyboard, mouse and joystick on the Pi 4's own USB, decoded
  on core 3; the RP2040 the rollback), opened 2026-11-22 beside SIMD Paths
  with its own state file; and one correction, §9B's "Manifest v2.2
  governs" (his N7 b).
- `Aminds_Strategic_Roadmap_v2.2.md` — history from 2026-11-22. **Current from
  2026-11-16 to 2026-11-22** (approved by Francesco, "Roadmap v2.2: «approvo» ; Q5, il
  font: a, disegnato da noi"; `docs/roadmap_v2_2_covering_note.md`): v2.1
  plus one milestone, **Disk Menu** (an F12 menu choosing DF0's diskette
  from the card; DF0 only, the machine running, a project-drawn font). It
  opened 2026-11-16 beside SIMD Paths with its own state file (his "1:a"). *(2026-11-17: this said its opening awaited his answer on running beside SIMD Paths, true only until 2026-11-16. Fixed, not worked around.)*
- `Aminds_Strategic_Roadmap_v2.1.md` — history from 2026-11-16. **Current
  from 2026-10-02** (approved with Manifest v2.1).
- `Aminds_Strategic_Roadmap_v2.0.md` — history. **Current from
  2026-09-29 to 2026-10-02**: nine milestones to *State of the Art* (§9B), the v1.x
  milestones kept as history (§9A). *(v1.5 was current from 2026-09-13,
  when Francesco instructed the addition of the **Platform
  Input** milestone (keyboard, mouse, joystick, and floppy drives
  virtual via ADF files), placed after Historical Boot and before
  Historical Validation. v1.5 also repaired a v1.4 defect: Section 7's
  sequence diagram had never listed Platform Output. Milestone order
  *(2026-09-04: this bullet said v1.3; v1.4 has been the current
  Roadmap since 2026-08-26 — it carries the Platform Output milestone,
  the performance measurement cadence and the held build reserve, and
  the state file has cited it since R0404. Fixed, not worked around.)*
  and current scope.
- **The active state file named in item 1 above** — the resumption
  point. *Named there and nowhere else, deliberately (R0400): this
  bullet used to name `CPU_MILESTONE_STATE.md` as "the active
  milestone", which item 1 had already declared closed history. A
  document that names the active state file in two places will
  eventually disagree with itself, and this one did.*
- `CPU_MILESTONE_STATE.md`, `MACHINE_TIMING_MILESTONE_STATE.md`,
  `MEMORY_SYSTEM_MILESTONE_STATE.md` — closed history, kept for
  precedent. Not resumption points.
- `docs/guides/GATE0_RESEARCH_PROTOCOL.md` — the Gate 0 research
  protocol: the two-family source discipline (completeness; source
  weighting) every Gate 0 research record is checked against at
  Gate 2. Installed 2026-08-28 by Francesco's instruction after six
  defects in two families across R0404–R0411.
- `docs/guides/CONCURRENT_RELEASE_PROTOCOL.md` — concurrent release batching
  (dependency gating, serialized integration, rollback) and the Gate
  Model Policy (which model runs which Gate — see below).
- `docs/adr/NNNN-*.md` — architectural decision records, one per
  significant architectural choice.
- `releases/RXXXX_ShortName/` — one folder per release: Release
  Document, `specs/`, `tests/` (`host/`, `target/`), `docs/`
  (validation evidence summaries), `src/` (Manifest §30.2).
  **A release's NEW tests go in that release's own `tests/`** — never
  appended to an older release's test file because its harness is handy
  (Francesco, 2026-09-22, after R0480 and R0482 wrote their cases into
  R0463's file). Reuse a harness by including it from the new file;
  amending an older release's assertions because a ratified rule changed
  is the one thing that still belongs where the assertion lives. *(R0455:
  these two bullets gave the paths as `ADR-*` and `RXXXX_ShortName/`.)* Release identifiers are sequential and permanent
  (§10.1) — never reused, even for an abandoned release.
- `.claude/settings.json` — project-scope configuration, versioned.
  **It carries no model pin.** *(R0400: this bullet described the
  Machine Timing design-phase pin as current. That phase closed
  2026-08-24 — this file's own override section says so — and the pin
  was never actually committed; it lived on disk only. Verified: the
  file contains a `permissions` block and nothing else.)* If a future
  phase pins a model, it changes by commit at a phase boundary, never
  mid-session.
- `.claude/agents/` — three subagents for Gate *escalation only*, never
  for the common case:
  - `gate-architecture-review` (Opus) — Gate 2, when Gate 0 already
    flagged genuinely new architecture or CPU state.
  - `gate-new-mechanism-implementation` (Opus) — Gate 3, same trigger,
    after Gate 2 passes.
  - `gate-deep-investigation` (Fable) — one specific Gate 3/4 finding
    that needs primary-source investigation, not a whole Gate.

  Invoke these explicitly by name. They are not auto-triggered by
  description-matching (Gate Model Policy, rule 14).

## Model policy in one line

Default Sonnet for every Gate of every release. Escalate only when
Gate 0's own dependency analysis finds genuinely new architecture or
CPU state — decided once, not re-decided per Gate. Full policy and
reasoning: `CONCURRENT_RELEASE_PROTOCOL.md`, section "Gate Model
Policy."

## Model changes are never a reason to stop

A standing rule, subordinate only to the Gate Model Policy itself:
**no session ever pauses work to ask Francesco to switch models.**
`/model` is a human-only CLI command; the session cannot execute it,
and must not request it. Model selection in this repository happens
through exactly three autonomous channels: session start (the
project's `.claude/settings.json`, or a `--model` flag Francesco
chooses himself), automatic per-request fallback (`fallbackModel`),
and subagent boundaries (frontmatter `model:`, or an explicit
per-invocation `model` override on the Agent tool). If the model a
policy calls for cannot be arranged through those channels, state the
gap explicitly in the step's artifact and continue on the model
actually in force — a recorded deviation, per rule 14, not a stalled
release.

## Machine Timing milestone — design-phase model override (CLOSED 2026-08-24)

> **This section is retained for the record; the phase it governed is
> closed.** The design phase ended with ADR-0015's Gate 2 (two Fable
> passes, union applied) and the pin's removal — which revealed the pin
> had never been committed: it lived on disk only, the perpetual
> uncommitted `.claude/settings.json` modification observed since
> R0328. Outside Machine Timing, model selection follows the Gate Model
> Policy's ordinary rules; the Memory System milestone starts with NO
> milestone-specific pin unless Francesco sets one.


Francesco has determined that the Machine Timing milestone (Roadmap
§9 — reconstructing deterministic historical timing and interleaving
it with the CPU model, DMA, and bus arbitration) is the most
architecturally complex and highest-risk phase of the project to
date. This overrides the Gate Model Policy's Sonnet/Opus default
(`CONCURRENT_RELEASE_PROTOCOL.md`, rules 11-13) for that milestone's
own **design phase only** — research, architecture design, technical
specification drafting, and this phase's own approval review (i.e.
everything up to and including Gate 2's Architecture Review verdict):

- **Primary model: Fable, effort Max**, for every step of research,
  design, technical specification, and approval review during the
  Machine Timing milestone's design phase. This user's own
  `~/.claude/settings.json` *(2026-09-09: this used to say "already forces `effortLevel: max` globally"; the file carries no `effortLevel` key today — read it, do not assume it)* was configured to force `effortLevel: max`
  globally — confirm Max effort is actually in effect for the work at
  hand rather than assuming it silently, per the No Magic Principle
  (Manifest §7.2). Confirming means reading the settings actually in
  force (this repository's `.claude/settings.json` and the user-level
  `~/.claude/settings.json`) and stating model and effort at the top
  of the step's artifact — never pausing the work to ask.
- **Fallback: Opus, effort Max**, engaged only once Fable is actually
  unavailable for the request at hand (rate-limited or otherwise
  inaccessible) — never substituted pre-emptively. Under the
  mechanism below this fallback is applied automatically, per
  request, by Claude Code itself (`fallbackModel`), which retries
  Fable on the next request rather than staying on Opus. One honest
  limitation, recorded here so it is not magic: the session cannot
  always observe that a given response was served by the fallback
  (Francesco can — the CLI shows it). The no-silent-escalation
  discipline (`CONCURRENT_RELEASE_PROTOCOL.md`, rule 14) is therefore
  kept in two parts: (a) every design-phase artifact opens by stating
  the model and effort the step was *configured* to run on, read from
  the settings files, not assumed; (b) every fallback the session can
  observe — a `model: fable` subagent invocation that fails and is
  retried on `model: opus`, or any fallback notice visible in
  context — is recorded explicitly in that step's artifact, with its
  reason. Session-level fallbacks only Francesco can see remain his
  to flag; the configured-model statement in (a) is what makes that
  audit possible.
- **Mechanism — autonomous by construction:** the design-phase pin
  lives in this repository's own `.claude/settings.json`, versioned
  in git:

  ```json
  {
    "model": "fable",
    "fallbackModel": ["opus"]
  }
  ```

  Every session opened in this repository therefore *starts* on
  Fable; there is no mid-session switch to perform, and none may be
  requested (see "Model changes are never a reason to stop" above —
  this section's previous wording, "run `/model fable` before
  starting", is retired for exactly that reason; see git history).
  For design-phase work the orchestrating session simply proceeds
  (Gates 0-1, per rule 15's protocol-level mechanism). For Gate 2's
  Architecture Review, invoke the `gate-architecture-review` subagent
  with an explicit `model: fable` override (falling back to
  `model: opus` only once Fable is confirmed unavailable for that
  specific invocation) — see that file's own "Machine Timing
  milestone override" section for the exact wording. The
  `gate-deep-investigation` subagent carries the same override for
  its own use during this milestone's design phase; see that file.
  Two boundary notes. First, the pin is repository-wide while it
  stands: a session Francesco opens for work *outside* the design
  phase during that window (ordinarily none — e.g. an escalated
  release's own Gate 3+ under the Concurrent Release Protocol) is his
  to start as `claude --model sonnet`, since CLI arguments take
  precedence over project settings — a session-start choice, never a
  mid-session switch; subagents are unaffected either way, because
  their frontmatter `model:` takes precedence over the session's
  model. Second, when the design phase closes (Gate 2 verdict carried
  to Francesco's approval), the pin is removed by deleting the two
  keys from `.claude/settings.json` (or the file, if nothing else
  lives in it) in an ordinary commit — a closure step the session
  performs itself and records in the milestone state file.
- **Scope boundary:** this override applies only to the phase named
  above, and only to Gates 0-2. `gate-new-mechanism-implementation`
  (Gate 3) is deliberately NOT included: unlike research, design, and
  specification, implementing an already-approved design is the same
  mechanical shape whether or not the design phase that preceded it
  ran on Fable, and the Gate Model Policy already trusts Opus with
  Gate 3 for every other escalated release. Whether a Machine Timing
  release's own Gate 3 also needs Fable/Opus is a decision for that
  release's own Gate 2 Architecture Review to make explicitly and
  record — the same per-release, evidence-based discipline rule 10
  and rule 14 already require — not a blanket decision made here in
  advance for the whole milestone. Gate 4 acceptance testing and Gate
  5 freeze for Machine Timing releases follow the Gate Model Policy's
  ordinary rules (Sonnet by default, Opus escalation per rule 13)
  unless Francesco extends this override explicitly. None of this
  changes anything about the CPU Architecture milestone's own model
  policy above.

## Build & validation

Do not assume a build/test invocation. CMake is in use
(`CMakeLists.txt` at the repo root), and exact targets/commands have
evolved across releases. Check `CMakeLists.txt` and the most recent
frozen release's own test-running notes **in the active state file
named in item 1** before running anything *(R0400: this said
`CPU_MILESTONE_STATE.md`, which is closed history)* — prefer whatever a recent release already
used successfully over guessing a new invocation.
