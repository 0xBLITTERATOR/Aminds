# Historical Boot readiness — exploratory research (Roadmap §6)

**Redaction note (2026-09-10):** B1.4/B1.6/B1.7's ROM words are withheld (milestone rule 1, conservative reading); the identification words B1.1–B1.3/B1.5 (header, version, size — the fields node0171/node02E3 describe) are kept pending Francesco's ruling on whether identification words fall under the rule; the earlier hex remains in git history.

**Standing:** Research, not a release. No Gates, no Freeze, may be discarded. Prepares the Historical Boot milestone's first Gate 0; it does not replace it — a Gate 0 must redo the source sweeps under `docs/guides/GATE0_RESEARCH_PROTOCOL.md` with full per-node dispositions. Written 2026-09-10 on the `wt-main` worktree at `ae63f910`; nothing outside `research/Historical_Boot_Readiness/` was touched.

**Configured model (§7.2):** `claude-fable-5-1`; no milestone pin (`.claude/settings.json` carries only `permissions`).

**Sources actually used, and their standing:**

| Source | Where | Standing |
|---|---|---|
| Repository (code, ADRs, state files) | `wt-main` | primary for Part A |
| AHRM node cache | `scratchpad/ahrm_full/` (746 nodes, `titles.txt`) | Authorized Ground Truth (§4.3.1); content sweeps with `LC_ALL=C /bin/grep -a` (A-iv-bis) |
| Kickstart 1.3 image | `/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom` (read-only, in place; 262,144 B; sha256 `ee05862d8102a084…`) | read per the coordinator's permission: header, entry words, version/ID words, tail, resident-module strings — **every reading is marked "read from the ROM image" with its offset**; nothing copied, committed, or disassembled at length |
| RKRM (Libraries / Devices) | **not present locally** — searched `scratchpad/` and `~` (`rkm|rkrm|kernel*ref*`); only filenames from an earlier session (`g2_rkm0301…`) with no files behind them | authorized but unavailable; every claim needing it is labelled |

**Labels.** *SOURCED* = a local node/file/offset carries it. *HYPOTHESIS* = plausible, not carried by any local source; Gate 0 must source or drop it. Where the corpus is silent, the record states what the sources DO say adjacent to the question (A-v).

---

## Part A — Model-side inventory (repository only)

Abbreviations: `mem`=`src/machine/am_memory.c`, `memh`=`include/aminds/am_memory.h`, `chip`=`src/machine/am_chipset.c`, `chiph`=`include/aminds/am_chipset.h`, `cia`/`ciah`=`src/machine/am_cia.c`/`.h`, `mach`=`src/machine/am_machine.c`, `cpu`=`src/machine/am_cpu.c`, `main`=`src/hal/rpi4/main.c`, `guest`=`src/hal/rpi4/guest.c`, `SF`=`CUSTOM_CHIPSET_MILESTONE_STATE.md`.

| # | Facility | EXISTS today (file:line) | MISSING / STUBBED (file:line) | Boot relevance |
|---|---|---|---|---|
| A1 | ROM window | 256 KB at `$FC0000` (`memh:140-142`; window table `mem:110-127`, row `0xFC0000-0xFFFFFF ROM UNCONDITIONED`); timed writes ignored (H-M5, `memh:482-487`); `am_memory_load_rom` rejects >256 KB, zero-fills shorter (`memh:429-445`). `$F80000-$FBFFFF` UNMAPPED per the ratified map (ADR-0016 D1; DiagROM question frozen by Francesco 2026-09-02, ADR-0016 lines 122-141) | **No 256 KB image path anywhere**: target loads an 8-byte synthetic ROM (`main:363-385,693`); guest runners load 8-byte vector images (`guest:136,342,457,567`); only `tests/execution/am_diagrom_run.c` loads a whole image from a file (`:6-9,150-200`) — host-side | **blocks** until a loading path exists (G1) |
| A2 | Reset overlay | Memory-owned decode flag (`memh:264-293`): while set, timed reads of `$000000-$03FFFF` come from `rom[]` (one image, no repetition — H-M6), writes there ignored (F-M2); power-on/reset asserts it (`memh:322-327`); level DERIVED from CIA-A PRA bit 0 after any CIA-A PRA/DDRA byte write (`mem:641-646`, `ciah:214-222`: DDRA=0 → pull-up → 1 → asserted); RESET instruction re-resets the chipset and re-derives it (`mach:388-465`); prefetch honours it (`memh:641-651`) | Overlay WIDTH is a convention (H-M6, `SF:570` "open — Historical Boot"): model overlays exactly 256 KB; node0171 says only "an additional copy of the system ROM responds starting at $00000000" and on some models "portions of the RAM still respond" | see G3 |
| A3 | Exception vectors / supervisor stack | Reset performs the two vector fetches through the timed bus and overlay (`am_machine.h:173-201`); after OVL clears `$0-$3FF` is chip RAM. `am_cpu_raise_exception` (12 sites), address error with Group-0 frame (ADR-0010/0011, 13 `am_cpu_raise_address_error` sites), privilege violation enforced (e.g. `handle_rte` → `enforce_supervisor_or_raise_privilege_violation`), undecoded opcodes → vector 4 (ADR-0021), autovectored entry `$60+4·level` (ADR-0012), TRAP #n, TRAPV, CHK, zero divide | Trace (vector 9): "no code generates it yet" (`cpu:1718`); bus error / double-bus-fault HALT: not modelled (`am_machine.h:213`); interrupt entry cost is convention X-C7 44(5/3) and **runs SHORT 3..7.5 CCK per entry** (H-6, ADR-0024 D5; `SF:563` — trigger "no later than the Historical Boot milestone opens") | Trace/BERR: degrade (HYPOTHESIS: debugger paths only); H-6: OWED at this milestone's opening |
| A4 | Odd reset SSP (P1-R3) | ROM longword 0 `$11114EF9` is odd; R0357 recorded that reset STORES it bit-faithfully (`releases/R0357_…/R0357_….md:37-41`) | untested against a real image | resolved by the ROM's first instruction (B1.4); residual is G3 |
| A5 | CIA-A / CIA-B core | One 8520 model, two instances (ADR-0022): PRA/PRB/DDRA/DDRB (`ciah:109`), timers A/B (`ciah:91-102`), E tick = 5 CCK (`ciah:203-211`), TOD 24-bit + alarm + latch (`ciah:114-128`), ICR (`ciah:168-175`), SDR input mode (`ciah:130-166`), ESYNC timing (ADR-0024, `mem:112-113`), CIA-A→INT2/PORTS and CIA-B→INT6/EXTER edge-latched into INTREQ (`chip:9396-9435`); port inputs idle `0xFF` (`cia:39-40`; node0131/0153) | Deferred (ADR-0022 D5 list, lines 228-262): SDR OUTPUT mode; FLAG source (CIA-A ack*, CIA-B INDEX*) has no driver; CNT edges NOT routed into Timer A (active divergence since the keyboard clocks CNT). TOD sources are conventions: CIA-B line wrap (verified), CIA-A frame wrap (CC-2 under H-9, `ciah:203-209`, `SF:566`) | timers/ICR sufficient (HYPOTHESIS on which timers 1.3 uses — no local source); INDEX: trackdisk-only (G6) |
| A6 | CIA-A port bits Kickstart reads | PA0 OVL wired (A2); SP/CNT keyboard fully wired (A13); PA6/PA7 fire idle 1 = not pressed | **PA1 LED*/filter written by the guest, consumed by nothing** (no HAL reader). **PA2 CHNG\*, PA3 WPRO\*, PA4 TK0\*, PA5 RDY\*: no driver** — pull-up 1 forever (`cia:39`). **PA6 left mouse button: no seam** (no writer of `port_a_input` in `chip`/`mach`) | PA2-PA5 are the trackdisk probe's inputs — G2 (idle value WRONG for "no disk": node01AA, CHNG latch SET at power-on) |
| A7 | CIA-B ports | PRA handshake lines (DTR/RTS out; CD/CTS/DSR in, idle 1); PRB MTR*/SEL0-3*/SIDE*/DIR/STEP* register-complete | nothing listens to PRB; nothing drives FLAG | G2/G6 |
| A8 | Interrupts 1-7, INTENA/INTREQ | INTENA `$7FFF`, INTREQ `$3FFF`, INTENAR/INTREQR, IPL derivation, INTEN master, level 7 only via the connector's `external_ipl` (ADR-0023; `chiph:730-1029` defines TBE, DSKBLK, SOFT, PORTS, VERTB, BLIT, AUD0-3, RBF, DSKSYN, EXTER). COPER has no constant because the hardware raises it by a Copper MOVE to INTREQ, routed like any write (ADR-0027) | H-6 (A3); H-7 sample point is a boundary-poll convention (`SF:564`) | sufficient; timing bias only |
| A9 | Chip identification | VPOSR bits 8-14 from the profile: PAL `$00`, NTSC `$10` (`chip:3236-3247`; node00A2); VHPOSR live | DENISEID `$07C` NOT claimed (ECS, `chip:2815`) → reads `$0000` where hardware returns "whatever value is left over on the bus" (node00A2, 8362) | cosmetic for 1.3 (HYPOTHESIS: node00A2 attributes the DENISEID read to V36) |
| A10 | Custom register window | **187 even offsets claimed, `$002…$1BE`** (decode `chip:2504…`; classes `chiph:678-716`): DMACON, INTENA/REQ, DSK*, ADKCON, SER*, POT*/JOY*, all BLT*, COP*, DIW/DDF, all BPL*, all SPR*, COLOR00-31, AUDx, CLXCON/CLXDAT, VPOSR/VHPOSR. Unclaimed offsets read `$0000`, writes vanish (H-M3) | Unclaimed OCS: `$000` BLTDDAT (dummy, node001C), `$028` REFPTR, `$02A/$02C` VPOSW/VHPOSW (deliberate — `memh:403-409`), `$038-$03E` strobes, `$08C` COPINS, `$1FE` NO-OP; ECS `$07C/$106/$1E4/$1C0+` | a Kickstart VPOSW/VHPOSW write would be lost — HYPOTHESIS whether 1.3 writes them (A-v: node0060 documents them, nothing says who writes them) |
| A11 | RAM sizing surfaces | Chip `$000000-$07FFFF`; slow `$C00000-$C7FFFF` ARBITRATED (`mem:114`, R0358); `$080000-$1FFFFF`, `$C80000-$D7FFFF`, all gaps UNMAPPED → read `$0000`, writes ignored (H-M1, `memh:22-24`); `$200000-$9FFFFF` DEVICE placeholder → same visible behaviour (`mem:112`) | open-bus value is a CONVENTION (`$0000`, H-M1, `SF:567`); no node states what an A500 returns on undecoded space (node00D3: "Reserved. Do not use.") | write-then-read sizing sees RAM exactly where RAM is — correct by construction; matters only if 1.3 compares a pattern against open bus (HYPOTHESIS) |
| A12 | Autoconfig `$E80000`/`$E90000`/`$200000` | DEVICE placeholders (`mem:112,116-117`) | no autoconfig protocol | a read of `$E80000` yields er_Type bits 7-6 = `00` = "Reserved" (node02C8), not a Zorro II board; HOW 1.3's `expansion.library` reacts is a HYPOTHESIS (RKRM absent) — G5 |
| A13 | Keyboard | USB → RP2040 (R0424) → UART packets → Pi bridge (R0422, `src/hal/am_input_bridge.c`) → `am_kbd_model.c` → CIA-A SP/CNT (`ciah:225-269`); power-up sync clocking + `$FD…$FE` (`am_kbd_model.c:262-266,295-314`; node0177), 85 µs handshake latch (ADR-0034 D9), Caps Lock, Ctrl-Amiga-Amiga → RESET packet | KCLK hard reset deliberately absent — node0179: "Valid for all keyboards except the Amiga 500" | complete for boot |
| A14 | Mouse / joystick | JOY0/1DAT counters + POTGO/POTGOR with seams (ADR-0033) | **no physical mouse on the HAL** (packet kinds MAKE/BREAK/RESET/STATUS); left button no seam (A6) | not needed for the hand screen; blocks Workbench use later (G7) |
| A15 | Serial port | SERDAT/SERPER/SERDATR, TBE/RBF, TXD/RXD pins (ADR-0032; `chiph:3389-3453`) | on the target NOTHING consumes TXD; only the host DiagROM driver decodes it | Kickstart's serial output invisible on the Pi — G8 |
| A16 | Disk DMA | DSKPT/DSKLEN (arming interlock)/DSKSYNC/DSKDAT/DSKDATR/DSKBYTR/ADKCON, read AND write engines, DSKBLK/DSKSYN (ADR-0031 D1-D4), word-granular seam `am_chipset_disk_input` | **no drive layer**: "No drive, no medium, no ADF layer exists" (ADR-0031 line 68); "no calls → read DMA waits indefinitely" (D3, lines 132-134); no motor/select/step/track/index/CHNG semantics | **G2 — the largest unknown before the hand screen** |
| A17 | Display path | Bitplane DMA (ADR-0026), Copper (0027), sprite DMA (0028), Denise playfield lores/hires/HAM/dual (0037), sprites (0038), collisions (0039), interlace (0040), colour LUT (0050), display sink → Pi framebuffer 16 bpp (0044/0049), line copy (0048), governor with zero-copy flip (0052 — RATIFIED and SHIPPED, `docs/adr/0052-…md:3-7`) | conventions CC-13…CC-21 with hardware-evidence triggers (`SF:577-594`); CC-16 HIRES with BPU 5/6 unsourced | sufficient for a 2-4-plane hires screen (HYPOTHESIS on the hand screen's mode — no local source) |
| A18 | Audio | Paula DMA + output + Pi PWM sink + rate match (ADR-0029/0045/0046/0047, R0447) | — | HYPOTHESIS: untouched at boot beyond `audio.device` init |
| A19 | 68000 coverage | 1,123 `handle_*` functions / 1,165 dispatch rows (`cpu:53858`, `am_machine.h:303`). Families present: ABCD/SBCD/NBCD, ADD/ADDA/ADDI/ADDQ/ADDX, AND/ANDI(+CCR/SR), ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR (reg+mem), Bcc/BRA/BSR, BCHG/BCLR/BSET/BTST, CHK, CLR, CMP/CMPA/CMPI/CMPM, DBcc, DIVS/DIVU, EOR/EORI(+CCR/SR), EXG, EXT, ILLEGAL, JMP/JSR, LEA/PEA, LINK/UNLK, MOVE (all EA), MOVEA, MOVE to/from CCR/SR, MOVE USP, MOVEM, MOVEP, MOVEQ, MULS/MULU, NEG/NEGX, NOP, NOT, OR/ORI(+CCR/SR), RESET, RTE/RTR/RTS, Scc, STOP, SUB/SUBA/SUBI/SUBQ/SUBX, SWAP, TAS, TRAP/TRAPV, TST; Line-A/F; prefetch queue (ADR-0035) | nothing in the 68000 ISA is absent; remaining debts are timing (H-2/H-3/H-8, S-1, `SF:561-565`) | sufficient |
| A20 | E clock | ESYNC class, transfer at the anchor (ADR-0024) | I-5/CC-11/CC-12 residuals (`SF:569`) | sufficient |
| A21 | Real-time pacing | Governor paces 1.00× at 0.01× overhead (ADR-0052) | per-component measurement owed for a Kickstart workload | Gate 4 owes a measurement |
| A22 | Target run path | `guest_run` seeds a guest by storage writes, loads an 8-byte vector image, resets, steps under the governor with display/audio/keyboard attached (`guest:119-136,477-480,585`) | every runner stops at `pc == $FFC` (HOSTSTUB, `guest:33,163,365,487`); no runner takes a ROM | G1/G13 |
| A23 | Getting bytes into the target image | guest binaries embedded as generated headers (`tools/embed_guest.py` → `guest_image*.h`, checked in; `CMakeLists.txt:2451-2469`); no SD/file I/O in the HAL | a checked-in header is FORBIDDEN for the ROM (`SF:733`: never committed, never in the tree, embedding artefacts untracked and local) | G1 |
| A24 | Licence / provenance | L2-d RESOLVED 2026-09-10 (`SF:733`); L1-d open (`LICENSE`, `docs/decisions/pending_decisions_2026-08-26.md:140-200`) | — | Francesco's: whether a locally built `kernel8.img` embedding the ROM may leave his machine |

---

## Part B — Source-side requirements

### B1. Read from the ROM image (file offsets; ROM base `$FC0000`)

| # | Offset | Bytes | Reading | Cross-check |
|---|---|---|---|---|
| B1.1 | `$000000` | `1111 4EF9 00FC 00D2` | word 0 `$1111` = ID code; word 1 `$4EF9` = JMP; longword at 4 = `$00FC00D2` = initial PC | node0171 verbatim; the 68000 takes longword 0 as SSP → `$11114EF9`, odd (P1-R3) |
| B1.2 | `$00000C` | `0022 0005` | version 34, revision 5 → 34.5 (1.3) | file name; `SF:733` |
| B1.3 | `$000010`/`$000018` | `0022 0002` / `exec 34.2 (28 Oct 1987)` | exec 34.2 | — |
| B1.4 | `$0000D2` | (four instructions; encodings withheld — milestone rule 1) | entry code, decoded by hand against the PRM encodings: **`LEA $00040000,A7`**, then `MOVE.L #$20000,D0 / SUBQ.L #1,D0 / BGT.S` — a countdown loop. **Verify at Gate 0** | the odd SSP is replaced before anything else — but a push from `$40000` lands at `$3FFFC`, INSIDE the overlay while OVL is set → G3 |
| B1.5 | `$03FFEC` | `0004 0000` | `$00040000` = ROM size | node02E3 (`MAGIC_SIZEOFFSET EQU -$14` from `$01000000`) — SOURCED |
| B1.6 | `$03FFE8` | (one longword; value withheld — milestone rule 1) | role NOT asserted | — |
| B1.7 | `$03FFF0` | (eight words; values withheld — milestone rule 1) | role NOT asserted; HYPOTHESIS: the last seven are autovector numbers 25…31 | no local source |
| B1.8 | strings | modules: `exec.library` (`$A8`), `expansion`, `graphics`, `layers`, `intuition`, `dos`, `mathffp`, `ramlib`, `icon`, `info`, `version`, `romboot` libraries, `workbench.task`; devices `audio`, `console`, `gameport`, `input`, `keyboard`, `timer`, `trackdisk`; resources `cia` (`ciaa`/`ciab`), `disk`, `keymap`, `misc`, `potgo`; `strap 34.4 (9 Dec 1987)`, `dos 34.3`, `intuition 34.3 (16 Nov 1987)`, rest `34.1 (18 Aug 1987)` | **no `battclock` string** → no RTC probe expected (HYPOTHESIS by absence); `"expansion ram"` at `$4E7A`; `"Workbench Screen"` at `$1E888`; `"Kickstart version %ld.%ld. Workbench version %ld.%ld"` at `$2F5E8` |

### B2. What the AHRM carries (each node read this session)

| Topic | Fact | Node |
|---|---|---|
| Reset map | ROM copy at `$00000000`; RAM "not available… Software must assume that memory is not available"; "The OVL bit in one of the 8520 Chips disables the overlay" | node0171 |
| ROM header | ID word, JMP `$4EF9`, next two words = initial PC | node0171 |
| RESET instruction | "works much like external reset or power on. All memory and AUTOCONFIG cards disappear… the CPU continues execution with the next instruction" | node0171 |
| ColdReboot | ROM size at `ROMEND-$14`; initial PC at `4(a0)`; `reset`+`jmp (a0)` share a longword ("CPU Prefetch executes this") — an exact ADR-0035 test case | node02E3 |
| Memory map | `FC 0000-FF FFFF 256K System ROM`; `E8 0000` "Boards appear here before the system relocates them"; `DC 0000` RTC "not accessible on all systems"; `C0 0000-D7 FFFF` slow memory | node00D3 |
| CIA-A port map | PA0 OVL, PA1 LED*/filter, PA2 CHNG*, PA3 WPRO*, PA4 TK0*, PA5 RDY*, PA6/7 fire; SP=KDAT, CNT=KCLK; CIA-A=INT2, CIA-B=INT6; CIA-B PRB drive lines; FLAG=INDEX* | node0117, node014A |
| Disk sensing | Table 8-5; "All drive motors turn off after system reset"; after motor on "wait for one half second (500ms), or for the DSKRDY* line to go low"; INDEX → level 6 | node018F |
| Disk change latch | "set when the drive is first powered on, or whenever there is no diskette"; reset by select+step; RDY- is an ID line with the motor off; DRESB- ~1 s at power-up, ~17 µs on RESET | node01AA |
| Interrupt bits | 15-bit INTENA/INTREQ table | node0036 |
| Disk interrupts | DSKSYNC L5 bit 12, DSKBLK L1 bit 1, INDEX L6 via FLAG | node0196 |
| Keyboard protocol / power-up / reset | bit order 6-5-4-3-2-1-0-7, 85 µs handshake; clocks 1s until handshake, then `$FD`…`$FE`; KCLK hard reset not on the A500 | node0173, node0177, node0179, node017B |
| Chip ID | VPOSR bits 8-14: PAL `00`, NTSC `10`, ECS `20/30`; 8362 has no DENISEID — bus leftover read | node00A2, node002D, node0060 |
| Autoconfig | unconfigured cards respond in `$00E8xxxx`; read registers return the top nybble; er_Type bits 7-6 `00`/`01` Reserved, `10` Zorro III, `11` Zorro II; A500 expands via the 86-pin connector | node02C7, node02C8, node0007, node020D |
| Guidelines | "Kickstart 2.0 uses the 8520… differently than 1.3 did"; direct CIA writes break `trackdisk.device` | node000D |

**Sweep record (bare pattern; dispositions).** `Kickstart` → 000D (used), 009E/00A0 (ECS, irrelevant), 02E3 (used). `OVL|overlay` → 0117, 012E (consulted), 014A, 0171 (used); 009F/00A1/00A9/00CE (genlock/sprite "overlay", irrelevant); 02B7/02B8 (Zorro timing, irrelevant). `power-up` → 0177/0179 (used), 0154/0172 (chapter heads), 01AA (used); 0110/017B/019D (consulted); 0022/002A/00AA/0271/0278/029B/029F/02B1 (**not read beyond the hit — Gate 0 must read them**). `FC0000|F80000` → 00D3 (used), 00D4 (A3000, irrelevant). `DENISEID` → 0011/0060/002D/00A2 (used), 00AD/025F (index). `autoconfig` (19) → 0007/0171/02C7/02C8/020D (used); indexes 01AE/0245/028A; Zorro III signal nodes 028B…02C6 (**title-only — Gate 0 must read them**). `RTC` → 00D3 (used); 0290 substring hit (irrelevant). `trackdisk|bootblock` → 000A/000B/000D, 0285 (index). `exception vector|vector table|supervisor stack` → **0 nodes**. `Workbench` → 009E/00A0/01D4 (irrelevant). `keyboard` (43): four used; the rest dispositioned by ADR-0034's record, not re-read. `LED` (160): substring; 0117/014A used. Figure check (A-iv-quater): the used nodes link **no image-only figure node** (link extraction; autoconfig diagrams are inline text).

### B3. What the local corpus does NOT carry

| Needed fact | Adjacent local statement (A-v) | Would carry it |
|---|---|---|
| exec's cold-start order (when OVL clears, when SSP moves into RAM, init order) | node0171; B1.4 | the ROM itself (Gate 0 host trace); RKRM *Libraries* Exec chapters (authorized, not local); Kickstart 1.2/1.3 disassembly literature — **not authorized ground truth; needs Francesco's admission as a secondary cross-check, as Emu68 did** |
| RAM sizing algorithm; how `$C00000` is added | node00D3; `"expansion ram"` string | same |
| `expansion.library` 1.3 on er_Type `00` | node02C7/02C8 | RKRM *Libraries* |
| `trackdisk.device` 1.3 boot probe and timeouts | node018F, node01AA | RKRM *Devices*; the ROM trace |
| `timer.device`/exec use of CIA timers and TOD | ADR-0022's sources | RKRM *Libraries* |
| the hand screen's mode/drawing | none | the ROM (a captured frame) |
| true open-bus value on undecoded A500 space | node00D3 | hardware evidence / schematics (H-M2, Francesco's admission) |
| 8520 behaviour where Appendix F is silent | ADR-0022 D5 | MOS 8520 datasheet (Francesco's admission) |

---

## Part C — Gap list and candidate first release

### C1. Ordered gap list

| # | Gap | Evidence | Consequence |
|---|---|---|---|
| **G1** | No way to load the 256 KB image on the target (8-byte synthetic ROMs only; checked-in header embedding forbidden for the ROM) | A1, A22, A23, `SF:733` | **blocks** |
| **G2** | No drive layer: CIA-A PA2-PA5 idle 1 whereas the CHNG latch is SET at power-on with no disk (node01AA) → model answers "disk present, not ready"; read DMA never completes | A6, A16 | **blocks or degrades** per trackdisk 1.3's timeouts (HYPOTHESIS either way). Smallest step: faithful *absent-disk* line semantics, not an ADF drive |
| **G3** | Writes under the overlay are dropped: entry sets A7=`$40000`; a push before OVL clears lands at `$3FFFC` and vanishes; node0171: some models' RAM "still responds" | A2, B1.4 | **blocks if it happens**; a host trace answers it in minutes |
| **G4** | Interrupt entry short by 3..7.5 CCK (H-6); trigger "no later than Historical Boot opens" | A3, `SF:563` | degrades; OWED at opening |
| **G5** | Autoconfig placeholders read `$0000`; open-bus H-M1 unsourced | A11, A12 | unknown → HYPOTHESIS benign |
| **G6** | CIA-B FLAG/INDEX*, CNT→Timer A, SDR output absent | A5 | degrades (trackdisk index L6) |
| **G7** | No mouse; left button no seam | A6, A14 | cosmetic now; blocks Workbench use later |
| **G8** | Serial TXD not wired to the Pi UART | A15 | cosmetic, high diagnostic value |
| **G9** | LED*/filter (PA1) unconsumed | A6 | cosmetic (first sign of life) |
| **G10** | Trace not generated; BERR/HALT absent; DENISEID/unclaimed read `$0000`; VPOSW/VHPOSW writes lost | A3, A9, A10 | degrades/cosmetic (HYPOTHESIS) |
| **G11** | CIA-A TOD source is a convention (CC-2/H-9) | A5 | degrades if wrong |
| **G12** | RTC placeholder | A11, B1.8 | cosmetic — no battclock in this ROM |
| **G13** | HOSTSTUB `pc == $FFC` stop in every runner | A22 | a ROM runner must not inherit it |

### C2. Candidate first release

**Name (proposal):** *Historical Boot 1 — Kickstart 1.3 cold start to the first ROM-driven frame.* One architectural concept: **the machine executes a real System ROM from reset.** Visible outcome: the first frame(s) Kickstart itself paints on the Pi's display — the hand screen if the probe path allows it, otherwise whatever it paints before it stops, captured and reported as such.

1. **ROM loading path (G1):** CMake cache variable `AMINDS_KICKSTART_ROM=<path outside the tree>` generating `${CMAKE_BINARY_DIR}/kickstart_image.h` at configure time (the `tools/embed_guest.py` shape, output in the build dir, `.gitignore`d, never in `src/`); without the variable the build stays today's image. `am_memory_load_rom` takes it unchanged. *Alternative to weigh at Gate 1:* firmware-side placement via `config.txt` — to be verified against the Raspberry Pi firmware documentation (not local); NOT asserted.
2. **A `kickstart_run` runner (G13):** no guest seed, no HOSTSTUB, reset → step under the governor with display/audio/keyboard attached (`guest:477-585`), plus two UART diagnostics: TXD decoded at SERPER's rate (G8, reuse `am_diagrom_run.c`'s decoder) and CIA-A PA1 transitions (G9).
3. **Absent-disk line semantics (G2):** CHNG* per node01AA (latch set at power-on/no disk; cleared only by select+step with a disk), RDY*/TK0*/WPRO* as "no drive" — an ADR-0031 amendment or a small ADR (device behaviour on CIA-A pins). Scoped to *no disk*; a drive/ADF layer is the milestone's second release.
4. **Gate 4 on the target (Francesco alone):** serial log + captured frame scrutinised pixel-wise before any "hand screen" claim; the owed real-time measurement on the Kickstart workload.

Preconditions: image local (done); never-commit rule honoured by construction; **Francesco's call:** whether a `kernel8.img` embedding the ROM may appear in shared validation artefacts (logs/captures fine; the binary not).

### C3. Gate 0 still to research (ROM in hand)

1. **Host-side dry run first** — an `am_kickstart_run` instrument (the `am_diagrom_run.c` shape) reporting: PC trace summary, first Illegal/unclaimed/placeholder access, every write under the overlay before OVL clears (G3), every CIA-A PRA read (G2), every `$E80000` read (G5), display-sink frames dumped to a viewable file. Decides whether the hand screen is reachable before any target session is spent.
2. Verify B1.4's four-instruction reading against the PRM.
3. Close or formally carry H-6 (G4).
4. Source or decide the autoconfig answer (G5).
5. Trackdisk 1.3 probe sequence and timeouts (RKRM Devices or the trace).
6. Re-run Part B's sweeps under the protocol; the unread `power-up` and Zorro nodes are named above.
7. The overlay's true width (H-M6) if item 1 shows accesses in `$040000-$07FFFF` under OVL.

---

## Top 10 gaps (one line each)

1. **G1** — no path to load a 256 KB ROM on the target (only 8-byte synthetic ROMs; checked-in embedding is forbidden for the image) — blocks.
2. **G2** — no drive layer, and the CIA-A disk-sense idle levels answer "disk present" (node01AA says the CHNG latch is set at power-on) while read DMA never completes — blocks or degrades.
3. **G3** — the entry code sets A7=`$40000`, so any push before OVL clears lands under the overlay where the model drops writes — blocks if Kickstart pushes early.
4. **G4** — interrupt entry runs 3..7.5 CCK short (H-6), whose trigger is exactly this milestone's opening — owed timing debt.
5. **G5** — autoconfig/open-bus reads return `$0000` by convention; er_Type `00` is "Reserved" per node02C8, but 1.3's reaction is unsourced.
6. **G13** — every target runner stops at `pc == $FFC` (HOSTSTUB); a ROM runner must not inherit it.
7. **G8** — Paula's TXD is not wired to the Pi UART, so Kickstart's only text channel is invisible on the target.
8. **G6** — CIA-B INDEX*/FLAG, CNT→Timer A routing and SDR output are absent (trackdisk-relevant later).
9. **G7** — no mouse device and no left-button seam (irrelevant for the hand screen, blocking for Workbench).
10. **G9/G10** — LED bit unconsumed; Trace/BERR unmodelled; DENISEID and VPOSW/VHPOSW unclaimed — cosmetic for 1.3 as far as the sources say.

## Candidate first release (three sentences)

*Historical Boot 1 — Kickstart 1.3 cold start to the first ROM-driven frame*: a configure-time, out-of-tree, untracked embedding of the local image plus a `kickstart_run` entry (no guest seed, no HOSTSTUB) that resets and steps the ROM under the shipped governor with display, audio and keyboard attached, with TXD and the LED bit echoed on the Pi UART as diagnostics. Its one model-side change is faithful absent-disk line semantics on CIA-A PA2-PA5 so the trackdisk probe fails fast instead of being told a disk is present, and its visible outcome is whatever Kickstart itself paints — the hand screen if the probe path permits — captured on the target by Francesco and scrutinised before any claim. Its Gate 0 must open with a host-side dry run of the image (an `am_diagrom_run`-shaped instrument) to settle G2/G3/G5 as facts rather than hypotheses, and must close or carry H-6, whose trigger fires at this opening; the licence question that remains Francesco's is whether a built `kernel8.img` embedding the ROM may ever leave his machine.

---

## Part D — Host dry run of the real image (2026-09-10, after the ROM became available)

Instrument: `tools/ks_dryrun.c` (built against the host library; loads the
image through `am_memory_load_rom`, resets, steps under the model's own
clock with a display sink that keeps the last frame; prints machine state
every 25 frames, the PC histogram over the ROM, the last 4,096 PCs, the
copper list at `COP1LC`; dumps the frame as PPM). `tools/ks_dryrun_nodisk.c`
is the same with ONE line added before the run: CIA-A `port_a_input` bit 2
(DSKCHANGE*) driven LOW, i.e. "no diskette" per node01AA. The ROM image was
read in place and is not part of this record; the logs carry register
values only. Logs and frames in `runs/`.

**D1 — the image runs.** `am_memory_load_rom` accepts it; reset takes SSP
`$11114EF9`/PC `$FC00D2`; no step ever fails; no access outside ROM, chip
RAM or slow RAM (`pc-elsewhere=0`). Timeline (PAL frames, 50 = 1 s):

| frame | what the registers say | source of the reading |
|---|---|---|
| 0 | `pc=$FC00D2 sr=$2700 ovl=1`, everything zero | `ks13_18s.log:1` |
| 17 | `COLOR00=$444` (the first grey), `ovl=0`, CIA-A `DDRA=$03 PRA=$02` (OVL driven low, LED bit high), CPU busy at `$FC060E/$FC0610`, `INTREQ=$0020` (VERTB pending, `INTENA=0`) | `:2` |
| 100 | `COLOR00=$888` (the second grey), `DMACON=$0200`, `INTENA=$4004` | `:6` |
| 150 | `COLOR00=$FFF`, `DMACON=$03F0` (bitplane, copper, blitter, sprite, disk DMA on), `INTENA=$602C`, `BPLCON0=$1302`, `DIWSTRT=$2C81`, `DDFSTRT=$38`, `COP1LC=$420`, CIA-A `PRA=$FC` (LED on) | `:8` |
| 250 | exec running (`$FC0000` bucket 1.5 M steps); the copper list at `$420` is graphics' default list (BPL1PT = 0, five sprite pointers); frame all `$FFF` | `:12` |
| 500 (disk-present idle levels) | **CPU in STOP at `$FC0F94` (`sr=$2000`) — exec's idle loop; trackdisk has selected DF0 with the motor on (CIA-B `PRB=$77`) and ARMED a read: `DSKPT=$2064`, `DSKLEN=$9CBE` (DMAEN, 7,358 words), `ADKCON=$1100`; `INTENA` gains DSKBLK; the screen `COLOR00=$780` with a `$380` band, `BPLCON0=0`** — and it stays exactly there to frame 900 (36.8 M of 39.4 M steps stopped) | `:22`, `:38`, histogram |
| 500 (DSKCHANGE* low) | **no read ever armed (`DSKLEN=$4000`), motor never on (`PRB=$FF`); the CPU busy in a 246-PC polling loop around `$FCC1E8–$FCC218`; `COLOR00=$FFF`, `BPLCON0=$0302` (no bitplane enabled), `DIWSTRT=$0581 DIWSTOP=$40C1`, `bpl_pt[0]=$5AC2` (a bitmap exists), `COP1LC` still `$420`; frame all white** | `ks13_nodisk_10s.log:22` |

**D2 — what this settles (facts, not hypotheses any more).**
- G1's model side is fine: the ratified map, the overlay derivation from
  CIA-A PRA, the reset sequence and the 68000 model carry Kickstart 1.3
  from `$FC00D2` through exec's initialisation into a running system with
  a copper-driven display in under three seconds of Amiga time, on the
  first try, with no step failure. The G3 fear (a push under the overlay)
  did not materialise: the overlay was released at or before frame 17 and
  execution continued normally.
- **G2 is the blocker exactly as predicted, and its first half is a
  one-bit fact:** with the idle `1` on DSKCHANGE* the trackdisk believes a
  disk is present, arms a track read that the model can never complete
  (ADR-0031 D3: no medium, "read DMA waits indefinitely") and the whole
  system parks in exec's idle STOP behind it. With the line LOW the probe
  concludes "no disk" and the boot proceeds into strap's disk-polling loop.
- **The hand is still not drawn within 10 s with the disk absent.** A bitmap
  is allocated and `DIWSTRT/DIWSTOP` are written to a small window, but no
  view with an enabled bitplane is ever displayed and `COP1LC` never
  leaves graphics' default list. Whether that is the model (a facility
  the drawing path needs — blitter, a timing detail, an interrupt — or
  the CPU) or the ROM's own behaviour on a machine with no drive at all
  (a real A500 with no drive connected does not exist; every A500 has
  DF0) is **the first question of the milestone's Gate 0**. The colours
  `$780`/`$380` seen in the disk-present run at the moment `BPLCON0` drops
  to 0 are a transient of the same path (the disk-absent run shows `$780`
  at frame 300 too), not an error colour.

**D3 — what this changes in Part C.** G2 splits: (G2a) the disk-absent
line semantics — CHNG* low at power-on / no disk, per node01AA — is the
one model-side change the first release needs and it is a convention on
CIA-A PA2 (with TK0*/RDY*/WPRO* decided in the same breath); (G2b) the
hand-screen drawing path after the probe is the open investigation, to be
run on the host with this instrument extended (a trace of the strap loop's
CIA/custom accesses, the copper lists graphics builds, blitter activity)
BEFORE any target session. The candidate first release's visible outcome
therefore has a fallback already measured: the ROM's own grey→grey→white
sequence and its running system are reachable today on the host; the hand
is the goal, not yet the certainty.
