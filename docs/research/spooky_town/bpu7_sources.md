# BPU = 7 on an OCS Amiga 500: what the sources say (R-BPU7, research under Roadmap §6)

Written 2026-11-07 by the `gate-deep-investigation` agent on **Fable 5.1** (`claude-fable-5-1`); no fallback was observed. Research only: no code and no other file were changed, nothing is committed. Every change this record could imply is a Reference correction (ADR-0023 A1) and an amendment of CC-14 and C-DN3, which is Francesco's decision.

## 1. The question

*Spooky Town* (an OCS A500 trackmo) writes BPLCON0 = `$7A00` (HIRES = 0, BPU = 111, HOMOD = 1, DBLPF = 0, COLOR = 1) in three stretches where it shows pictures. The machine and the Frozen Reference draw them black: CC-14 (`src/machine/am_chipset.c:4069`, mirrored at `reference/src/machine/am_chipset.c:4155`) makes Agnus fetch nothing for BPU = 7, and C-DN3 (`src/machine/am_denise.c:1202`, `:1386`) makes Denise mask every plane. Both conventions' trigger is "a hardware result for BPU = 7".

Sub-questions: (1) how many planes Agnus fetches with BPU = 7 in lores; (2) how Denise treats BPU = 7 and where planes 5 and 6 come from; (3) whether HAM is active with HOMOD = 1 and BPU = 7; (4) OCS against ECS.

## 2. Authorized Technical Ground Truth

Local corpus `/home/francesco/ahrm_adcd21` (Amiga Hardware Reference Manual, Developer CD 2.1 AmigaGuide/HTML). Searched for `BPU` across all 748 nodes (hits: node0022, node0068, node0077, node008F, node0092, node0098, node00A3, node024B) and for `not used`, `BPLxDAT`, `hold-and-modify`, `four bitplanes`; every hit read.

- **node0068** (*Bitplanes and Color / Selecting the Number of Bitplanes*), Table 3-5: `111                     Value not used.`; `110         6           PLANES 1 - 6 **`; `** Sixth bitplane is used only in  dual-playfield mode  and in hold-and-modify mode`.
- **node0092** (*Playfield Hardware / Summary of Playfield Registers*): `Bits 14, 13, 12 -  BPU2, BPU1, BPU0 ... 111 not used`; `Bit 11 -  HOMOD ... 0 = hold-and-modify disabled; extra-half brite ( EHB ) enabled if  DBLPF =0 and  BPUx =6`.
- **node0022** (*Appendix A / BPLCON0*): `BPU  =Bitplane use code 000-110 (NONE through 6 inclusive)`; `HOMOD=Hold-and-modify mode (1 = Hold-and-modify mode (HAM); 0 = Extra Half Brite (EHB) if HAM=0 and BPU=6 and DBLPF=0 then bitplane 6 controls an intensity reduction in the other five bitplanes)`. BPLCON0 is listed `A D( E )`: Agnus and Denise each decode it.
- **node008F** (*Advanced Topics / Hold-And-Modify Mode*): `In hold and modify mode, you use all six bitplanes.`; `If only five bitplanes are used, the data from the sixth plane is automatically supplied with the value as 0.`; `The following bits in BPLCON0 must be set for hold-and-modify mode to be active: ... Bits BPU2, BPU1, and BPU0 - bits 14, 13, and 12, are 101 or 110 (five or six bitplanes active).`
- **node0023** (*Appendix A / BPLxDAT*): `These registers receive the DMA data fetched from RAM by the bitplane address pointers described above. They may also be written by either microprocessor. They act as a six-word parallel-to-serial buffer for up to six memory bitplanes (x=1-6). The parallel-to-serial conversion is triggered whenever bitplane #1 is written, indicating the completion of all bitplanes for that word (16 pixels).`
- **node0069** (*Selecting Horizontal and Vertical Resolution*): `Note that in high resolution mode, you can have up to four bitplanes in the playfield`.
- **node00A3** (*Appendix C / SuperHires Mode*, ECS): BPU is `Depth of SuperHires mode (1 or 2)`; nothing on 111.

**What the AHRM settles:** BPU = 111 is outside the defined range ("Value not used", "000-110"); BPLxDAT are six independently writable registers whose serialisation is triggered by a write to BPL1DAT only; HAM's documented activation requires BPU = 101 or 110. **What it does not settle:** any behaviour for BPU = 111 on either chip, on OCS or ECS. The ROM Kernel Reference Manuals and the MC68000 manual have no bearing on a Denise/Agnus decode of an undefined field and are not held locally; no claim below rests on them. **The Authorized Ground Truth is silent on all four sub-questions.** The AHRM's silence is exactly what CC-14 and C-DN3 recorded (R0410 research record, item 3: "BPU=111's silence").

## 3. Hypothesis-grade sources

All of this section is hypothesis-grade (Manifest §4.3.1 item 4; the WinUAE/vAmiga policy of 2026-09-11). Nothing here is ground truth and nothing is a code donor; vAmigaTS is AGPL and was read, not copied.

### 3.1 WinUAE, `tonioni/WinUAE` at commit `3ce96be0ecf11b04fd004d08df4f246401e6784e` (master, read 2026-11-07)

- **Agnus side, `custom.cpp:1031-1037`** (`create_cycle_diagram_table`): after clamping planes above the resolution's maximum to 0 (`if (rplanes > max_planes) rplanes = 0;`), it reads `if (rplanes == 7 && fm == 0 && res == 0 && !aga_mode) { rplanes = 4; }` and stores `real_bitplane_number[fm][res][planes] = rplanes`. `GET_PLANES_LIMIT` (`:973-978`) returns that table; the fetch slot test is `if (plane >= 1 && plane <= bplcon0_planes_limit)` (`:9547`). Reading: **non-AGA, lores, BPU = 7 → the DMA sequencer runs the 4-plane diagram; planes 5 and 6 get no fetch slot and no pointer movement.** In hires the max is 4, so BPU = 5, 6, 7 → 0 planes fetched. The comment above the function (`:970-971`) credits only the "planes > available DMA slots" rule to a demo (Sanity WOC); the 7 → 4 rule carries no comment.
- **Denise side, `drawing.cpp:3180-3190`** (`update_fmode`): `denise_planes = GET_PLANES(bplcon0_denise);` is reduced to 0 only for hires with more than 4 planes (and SHRES cases); **in lores, 7 stays 7 on the Denise side**. `drawing.cpp:2890`: `bplehb = (denise_planes == 6 || (!aga_mode && denise_planes == 7)) && !bplham && !bpldualpf && ...` — **BPU = 7 without HOMOD is EHB on OCS/ECS**. `drawing.cpp:2888`: `bplham = (bplcon0_denise & 0x800) != 0;`; `drawing.cpp:6572-6574`: `if (denise_max_planes == 7 && bm == CMODE_HAM) { denise_max_planes = 6; }`; `:6584`: `if (denise_max_planes <= 4 && bm == CMODE_HAM) { bm = CMODE_NORMAL; }`. The OCS/ECS decoder `decode_ham_pixel_fast` (`:4408-4415`) uses bits 5-4 as control and bits 3-0 as data. Reading: **HOMOD = 1 with BPU = 7, lores, non-AGA → HAM6 over six planes.** The plane 5/6 pixel data is whatever BPLxDAT last received (no fetch arrives for them); WinUAE has no OCS/ECS distinction anywhere in this path (`!aga_mode` and `ecs_denise` only for KILLEHB).

### 3.2 vAmiga, `dirkwhoffmann/vAmiga` at commit `f51a6bf9e4e19387a27a31b149ef298f6f6807f8` (master, read 2026-11-07)

- **Agnus side, `Core/Components/Agnus/Sequencer/SequencerBpl.cpp:549-607`** (non-AGA branch of `computeFetchUnit`): lores `case 7: computeLoresFetchUnit <4> (); break;`; hires `case 1..4` only, `default: computeHiresFetchUnit <0> ()` (so hires BPU = 5, 6, 7 → nothing). `computeLoresFetchUnit<channels>` (`:610-625`) emits `BPL_L5`/`BPL_L6` and their `_MOD` variants only when `channels >= 5/6`: **with 4 channels, planes 5 and 6 are neither fetched nor advanced nor modulo-added.**
- **Denise side, `Core/Components/Denise/DeniseRegs.cpp:760-778`** (`Denise::bpu`): non-AGA: `// An invalid value enables all 6 planes` / `return  bpu <= 6 ? bpu : 6;`. `Denise.h:1124-1129` documents this value as "how many shift registers are loaded with the values of their corresponding BPLxDAT registers at the end of a fetch unit". `Denise.cpp:180-207`: with `bpu() == 6`, `shiftReg[4] = bpldatPipe[4]` and `shiftReg[5] = bpldatPipe[5]` are loaded; `DeniseRegs.cpp:374-387` (`setBPLxDAT`): a write to any BPLxDAT (DMA or CPU/Copper, `pokeBPLxDAT<x, Accessor>`) stores `bpldat[x]`; the write to plane 1 copies all eight `bpldat[]` into the pipe. **Planes 5 and 6 therefore show the last value written to BPL5DAT/BPL6DAT by anyone, repeated every word.**
- **HAM, `Denise.h:1138`**: `hamMode6(v) = ham(v) && (lores(v) || isAGA()) && bpu(v) < 7` — with `bpu()` = 6 for BPU = 7, **HAM6 is active**. (Aside, out of this question's scope but touching C-DN3's other branch: vAmiga has no `bpu >= 5` condition for HAM, so it also runs HAM with BPU ≤ 4; WinUAE turns HAM off at ≤ 4 planes (`drawing.cpp:6584`). The two disagree there; node008F's bullet 4 sides with WinUAE. Not resolved here.)
- **Provenance, vAmiga issue #154** (2019-09-02, "Issue with BPU values greater than 6", closed 2019-09-05): the author first implemented "invalid numbers are treated as being 0"; a commenter (Alessandro1970, 2019-09-03) quoted two community texts: "When you set 7 bpl Denise treat is as 6 bpl which is halfbrite. ... only 4 dma channels are active ... all 6 bpldat registers are used. You then put some data in bpldat5 and bpldat6 with processor or copper" and "First 4 bits of color index is fetched from BPL1DAT-BPL4DAT ... which are filled through DMA channels. 5th and 6th bit of color index is taken from BPL5DAT and BPL6DAT which are NOT disturbed by DMA." — then: "This hack expects side-effect both from Agnus (7 planes is identified as 4 plane mode DMA cycle diagram) and Denise (7 planes = 6 plane mode enabled)" and "This only with Fat Agnus version because the old Amiga 1000 Agnus has something less internally...". The author's closing: "Now BPU = 7 is handled correctly." Issue #155 then added the hardware test below. The EAB post (`eab.abime.net/showthread.php?p=484327`) and the ADA thread (`ada.untergrund.net/?p=boardthread&id=442`) those quotes come from were **unreachable on 2026-11-07** (anti-bot wall; connection refused); they are cited here only at second hand.

### 3.3 vAmigaTS hardware photograph, `dirkwhoffmann/vAmigaTS` at commit `bdbc379862f5a1de6f5e9c8c298597c0079a4942`

Test `Denise/Registers/BPLCON0/invplanes1` (README: "Switches on 7 bitplanes (invalid value) and manually writes to BPL5DAT and BPL6DAT."). Reference photos present: `invplanes1_A500_ECS.JPG`, `invplanes1_A1200.JPG`. **There is no `_A500_OCS` photo for this test** (sibling tests such as `Agnus/Registers/DMACON/bpumod1` have both). "A500_ECS" names the suite's A500 with an ECS Agnus; whether its Denise is 8362 or 8373 is not stated in the suite.

What `invplanes1.s` programs (read, not copied): all six BPLxPT at the same buffer filled with `$CC` bytes (pixel pairs on/off), COLOR00 = `$000` inside the blocks, COLOR15 = `$00F`, COLOR16 = `$FF0`, COLOR31 = `$F00`; lores blocks with `BPLCON0 = (7<<12)|$200` (BPU = 7, HOMOD = 0, DBLPF = 0): block 1 BPL5DAT = 0, BPL6DAT = 0; block 2 BPL5DAT = `$FFFF`, BPL6DAT = 0; block 3 BPL5DAT = 0, BPL6DAT = `$FFFF`; block 4 both `$FFFF`; then hires blocks with `(7<<12)|$8200` and the same four BPL5/6DAT combinations.

What the A500_ECS photo shows [read by this record from the image; the arithmetic is mine]:
- block 1: blue/black vertical stripes = codes 15/0 from four fetched planes;
- block 2: red/yellow stripes = codes 31/16 → **plane 5 is displayed and holds the static BPL5DAT value** (had Agnus fetched plane 5 from memory, it would carry `$CCCC`, not `$FFFF`);
- block 3: darker blue/black = codes 47/32 under EHB → **plane 6 is displayed from the static BPL6DAT value and EHB is active with BPU = 7**;
- block 4: dark red/olive = codes 63/48 under EHB, consistent with the same reading;
- hires blocks: **nothing displayed** (only the red marker lines) → BPU = 7 in hires shows no playfield.
The A1200 photo shows different output (AGA treats 7 as a valid count), confirming that the trick is non-AGA.

This photograph is the only hardware result found. It is community-captured, on an ECS-Agnus A500 of unstated Denise, and it tests the EHB case (HOMOD = 0), **not the HAM case `$7A00`**.

### 3.4 Community write-ups (hypothesis-grade; none states its test hardware)

- gigabates, *Inside the Machine* (blog.grahambates.com, 2024-10-23): "On OCS there's a trick where you request a screen with 7 bitplanes ... What you actually get instead is 6 bitplanes, but planes 5/6 have DMA switched off"; "For each pixel in a HAM6 image, bitplanes 5/6 contain the control bits ... The constant values we can put in bpl5dat and bpl6dat are:"; calls the result "HAM7"; "7 is a valid number of bitplanes on AGA, which means that this trick won't work" there.
- Jeroen Knoester, *Copper Chunky* (powerprograms.nl): "The display will work as if it has 6 active bitplanes, but Agnus will only fetch 4 of them."; "They can now be manually set using writes to BPLDAT5 and BPLDAT6."; "undocumented hardware feature of the OCS/ECS custom chip set"; tested, by its own caption, in WinUAE.

## 4. Agreement and disagreement

| sub-question | WinUAE | vAmiga | hardware photo (ECS Agnus A500) | community texts |
|---|---|---|---|---|
| (1) Agnus fetch, lores BPU = 7 | 4 planes | 4 planes | 4 planes (planes 5/6 not overwritten by DMA) | 4 planes |
| (1b) hires BPU = 7 | 0 planes | 0 planes | nothing displayed | — |
| (2) Denise plane count | 7 kept, decoded as 6 (EHB/HAM6) | 6 | 6 (EHB fired; codes 16-63 visible) | 6 |
| (2b) planes 5/6 source | last BPLxDAT content | last BPL5DAT/BPL6DAT write, any writer | static BPL5DAT/BPL6DAT values | same |
| (3) HOMOD = 1 → HAM | HAM6 active | HAM6 active | **not tested** | "HAM7" used in shipped OCS demos |
| (4) OCS vs ECS | no distinction modelled | no distinction modelled | ECS Agnus only; Denise unknown | "OCS/ECS"; one remark excludes the A1000's Agnus |

They agree on everything they cover. The disagreement is not between them but between the hypothesis-grade corpus as a whole and the Authorized Ground Truth, which is silent.

## 5. Still unknown

1. **No hardware result on an OCS Agnus (8370/8371) with an OCS Denise (8362).** The one photo is ECS Agnus; both emulators assume OCS = ECS here. The A1000 remark in issue #154 is a bare assertion.
2. **No hardware result for the HAM case** (HOMOD = 1, BPU = 7). HAM activation is inferred from the EHB photo (Denise's "7 = 6" decision) plus node008F's HAM conditions; the demos that ship "HAM7" are indirect evidence that it works on real OCS A500s.
3. **Pointer and modulo behaviour for planes 5/6** under BPU = 7 (both emulators: untouched) has no hardware source at all.
4. **Mid-line edges** (BPU changed to or from 7 inside a line) — nothing anywhere.
5. **What *Spooky Town* itself writes to BPL5DAT/BPL6DAT** in the three stretches was not examined; it decides what the pictures would look like, not what the hardware does.

## 6. What a fix would need to decide (no code proposed)

1. Whether a community hardware photograph on an ECS-Agnus A500 plus two concurring emulators meets the "hardware result" trigger of CC-14 and C-DN3, or whether the trigger stays open until an OCS-chipset capture exists. This is the gate; it is Francesco's.
2. If accepted, the convention would be rewritten as (lores only): Agnus fetches with the 4-plane pattern — planes 5/6 take no slot, no increment, no modulo; Denise treats BPU = 7 as 6 planes, so planes 5/6 show the current BPL5DAT/BPL6DAT content; EHB and HAM then follow their existing rules for six planes. Hires BPU = 7 stays as today (nothing fetched, nothing shown): the photo supports it.
3. Whether the OCS = ECS assumption is recorded as a hypothesis in the amended rows (it would have to be), and whether the HAM case is recorded as inferred rather than observed.
4. The Reference correction procedure (ADR-0023 A1): patch, tag, the acceptance set re-run at epsilon = 0 (none of *State of the Art*, *Capricorn One*, *Workbench 1.3* is known to use BPU = 7; this must be checked, not assumed), and the tests that pin the old convention amended where they live: `tests/machine/test_bitplane_dma.c` group 8 (`:1319-1332`) and `tests/machine/test_denise_playfield.c` (`:1951-1968`).
5. Whether the out-of-scope disagreement on HAM with BPU ≤ 4 (vAmiga on, WinUAE and node008F off) is left in C-DN3 as it stands (it is; nothing here fires that half).

## 7. Sources consulted

AHRM local corpus (nodes 0022, 0023, 0027, 0068, 0069, 0077, 008D, 008F, 0092, 0098, 00A3, 024B); `releases/R0410_Bitplane_DMA/docs/research_bitplane_dma_ground_truth.md`; `CUSTOM_CHIPSET_MILESTONE_STATE.md` rows CC-14 and C-DN3; WinUAE `3ce96be0`; vAmiga `f51a6bf9`; vAmigaTS `bdbc3798` (README, `invplanes1.s`, `colors.s`, the two photographs); vAmiga issues #154 and #155; blog.grahambates.com (2024-10-23); powerprograms.nl *Copper Chunky*. Unreachable: EAB p=484327, ADA thread 442. Web searches found no listing for *Spooky Town* on Pouet or Demozoo.
