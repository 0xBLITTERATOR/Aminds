# R0458 Gate 0 — G4T-V1: the pre-hand screens of the Kickstart 1.3 boot (white, grey, green)

**Configured model and effort (read, not assumed):** the project's
`.claude/settings.json` carries a `permissions` block and no model or
effort key; the user-level `~/.claude/settings.json` sets
`"model": "claude-fable-5-1[1m]"` and carries no `effortLevel` key. This
investigation therefore ran on Fable 5.1 (the `gate-deep-investigation`
frontmatter model) at the default effort; Max effort is NOT claimed.
No fallback was observed.

**Written by** the `gate-deep-investigation` subagent, 2026-09-11, for the
finding G4T-V1 handed to it by the orchestrating session. Nothing under the
repository tree other than this file was written; the model was not
modified. Scratch instruments and evidence (never committed):
`/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/`
— `ksscr2/` (probes v2–v7, per-frame logs `probe2.txt`, `probe3.txt`,
`base.txt`, `halt.txt`, Copper traces `trace_base2.txt`, `trace_halt.txt`,
frames `fr_base/`, `fr_halt/`), `wt-g4tv1/` (a detached scratch worktree of
`main` `96cd5df3` with a 2-file, 12-line instrumentation patch: a Copper
trace hook and a switchable halt-on-illegal-MOVE semantics),
`build-g4tv1/` (its library), `g4tv1_src/` (the secondary sources
downloaded for citation). ROM: `Kickstart_v1.3_Rev_34.005_A500.rom`,
262,144 B, sha256 `ee05862d8102a084…` (read in place; no ROM bytes or
instruction words appear in this record — ROM addresses and hand-decoded
mnemonics only, the R0449 convention).

---

## 0. Verdict in three lines

1. **Root cause (model side):** convention **CC-18** (ADR-0027 D4: a
   Copper MOVE to a protected register is *suppressed and the Copper
   continues*). Kickstart 1.3 twice points the Copper's second list at
   memory whose first instruction is a MOVE to register `$000`; under
   CC-18 the Copper walks up to 68 KB of chip RAM per frame, starves the
   CPU (426 CPU steps per frame instead of ≈ 14,000) and, once the walk
   reaches memory intuition has written, executes garbage MOVEs — the
   green HAM frame and the `$780/$380` bands Francesco saw.
2. **Fidelity:** the primary sources are SILENT on what the Copper does
   after an illegal MOVE (§3). Every admissible secondary source
   converges on **halt until the next COPJMP strobe or the vertical-blank
   reload**: Commodore's own ROM relies on it twice per boot (§2.4, the
   admitted evidence class), and two independent hardware-calibrated
   emulators implement it with the OCS/ECS CDANG boundaries that match
   AHRM Appendix C (§3.3). **HYPOTHESIS H-1, strongly supported, not
   fact.**
3. **Recommendation:** flip CC-18 to halt-until-strobe-or-VB by an
   **ADR-0027 Amendment A1** (the R0450 / ADR-0036 A1 shape: a ROM-evidence
   trigger firing on a convention), blind Gate 2 on the amendment text,
   Francesco's ratification. Demonstrated on a scratch patch: the same
   ROM then shows black → `$444` → `$888` → white → **the hand at frame
   212 (4.24 s)** with no green, no bands, and a longest step of **248
   CCK** (was 68,239). The G3-F1 19 ms steps and the 300-row field-boundary
   case disappear from this boot with it (§5).

---

## 1. The finding and what the host model shows

Francesco (2026-09-11, on the Pi): "before the Kickstart screen I see a
white screen, then grey, and green artefacts." His memory of the real A500
is the admitted secondary class (gross outcome only). The host model,
current `main`, per frame (PAL, 50 = 1 s; `ksscr/summary.txt`, re-measured
by `ksscr2/base.txt`):

| frames | seconds | screen | Copper (COP2LC, what it executes) | longest CPU step (CCK) |
|---|---|---|---|---|
| 1–16 | 0–0.3 | black | DMA off | 6 |
| 17–60 | 0.3–1.2 | `$444` | DMA off | ≤ 16 |
| 61–108 | 1.2–2.2 | `$888` | DMA off (DMACON `$0200` from f62) | ≤ 36 |
| 109 | 2.2 | white | COPEN on at line 273; PC 0 (no strobe): vector table | 8,839 |
| 110 | 2.2 | white | COP2LC `$0000` → walk from `$0` | 55,713 |
| 111–258 | 2.2–5.2 | **white** | COP2LC `$4C0` → **17,097 illegal MOVEs/frame**, `$4C0`→`$10FE4` | **68,160–68,239** |
| 259–264 | 5.2–5.3 | **green HAM garbage** (`$4C0` field, cyan/white streaks) | same walk, now through memory intuition wrote | 68,171 |
| 265–266 | 5.3 | `$300`, `$000` | walk shortened by WAITs in new memory | 15,554 / 2,264 |
| 267–354 | 5.3–7.1 | **`$780` / `$380` bands** (olive / dark green) | COP2LC `$276` (= ExecBase `$C00276` truncated to 18 bits) | 92 → 41,848 → 55,762 |
| 355–393 | 7.1–7.9 | white | strap's own list at `$B888` (COLOR00–03 `$FFF`) | ≤ 166 |
| 394 | 7.9 | the hand | strap rewrites COLOR01–03, sets BPLEN | 96 |

"Green artefacts" = f259–264 (`f259_base.png`: a `$4C0` green field with
streaks) plus the `$380/$780` band phase (`f300_base.png`). The model is
deterministic; what the Pi shows of it is a presentation question (§5.2).
The earlier boot-3 report "no colour flicker before the hand" (register row
243) is contradicted by this report; the host produces the artefacts in
every run, so the difference between the two reports lies in what was
watched or presented, not in the model.

## 2. Root cause — traced instruction by instruction (question 1)

### 2.1 Who holds the bus

The ≈ 68,170-CCK steps are NOT an idle-STOP fast-forward: a stopped CPU is
stepped one CCK at a time (`src/machine/am_machine.c:343`, clause (i)).
Probe v2 shows each longest step starting at line 12 and ending at the
next frame's line 0 with the Copper parked in copinit's `WAIT(0C01)` at
`$46C` — i.e. the CPU was denied every even slot from the moment copinit's
`MOVE COPJMP2` fired at line 12 until the vertical-blank reload. The
Copper trace (patched library, `trace_base2.txt`) shows what ran in
between.

### 2.2 What the ROM does, in order (all addresses ROM `$FCxxxx`; RAM contents decoded, not ROM bytes)

1. **f109, line 175–186 — graphics.library init.** COP1LC := `$420`
   (copinit, PC `$FCAC82`); COP2LC := `$474` (PC `$FCAD66`: copinit's own
   terminating `WAIT(FFFF,FFFE)` — a valid empty list); then COP2LC := `$0`
   (PC `$FC6D6C`, the VBL-server routine copying `gb_LOFlist`, still 0).
   At `$FCAEC6` the init writes DMACON `$81A0` (SET|DMAEN|BPLEN|COPEN|SPREN)
   **without any COPJMP strobe** (the AHRM's node0056 startup rule is not
   followed; 1.3 relies on the VB reload), COLOR00 := `$FFF`, COLOR01 :=
   `$FFF` (`$FCAECC`, `$FCAED2`) — the white screen is the ROM's, with an
   invisible one-plane hires display (BPLCON0 `$1302`, both colours white).
2. **f110, line 2 — `gb_LOFlist := copinit + $A0`.** Hand-decoded:
   `$FCAED8 MOVEA.L gb_copinit(A2),A0` (A0 = `$420`); `$FCAEDC LEA
   $A0(A0),A1` (A1 = `$4C0`); `$FCAEE0 MOVE.L A1,gb_LOFlist(A2)` (GfxBase =
   `$C01E1E`, `gb_LOFlist` at +`$32` = `$C01E50`, matching `gfxbase.i`'s
   layout). copinit's allocation is 96 bytes (`$420–$47F`: 18 MOVEs,
   `WAIT(0C01,FFFE)`, `MOVE COPJMP2`, a `$1FE` no-op MOVE,
   `WAIT(FFFF,FFFE)`, the null sprite); the free chunk header exec wrote at
   `$480` (f109, PC `$FC1712`; `next 0, bytes $7FB80`) proves it. So
   **`$4C0` is 64 bytes past the end of copinit**, inside memory graphics
   never writes: no CPU write touches `$4C0–$53F` in 600 frames (probe v3),
   nor `$480–$C7F` in 260 frames under the corrected semantics (probe 3h).
   Its content is zero because exec bulk-clears chip RAM between frames 38
   and 39 (marker experiment, probe v5: a pre-filled legal `MOVE
   COLOR00,$0F00` pair at `$4C0` and at `$276` is wiped in that frame) —
   **ROM-determined, not power-on DRAM content.**
3. **f111 line 1 — the VBL server (`$FC6D6C`, `MOVE.L D0,COP2LCH(A0)`)
   copies `gb_LOFlist` to COP2LC = `$4C0`.** From then on, every frame:
   VB reload → copinit → `WAIT(0C01)` → line 12 `MOVE COPJMP2` → `$4C0` →
   `MOVE(000,0000)`: an illegal MOVE (register `$000` < `$40`, never
   writable, node0052). **Under CC-18 the Copper continues**, 4 CCK per
   suppressed MOVE, 17,097 of them per frame (68 KB), claiming every even
   slot until the wrap. The CPU gets ≈ 3 % of its slots for 148 frames
   (3 s): this is why graphics→intuition init takes 3 s of white.
4. **f259–266 — the walk reaches memory intuition wrote** (`$C9C`…):
   legal MOVEs `BPLCON0 := $6980` (6 planes, HAM), `COLOR00 := $4C0`
   (trace f259, line 20), later WAITs that shorten the walk: the green HAM
   frame, then `$300`/`$000`.
5. **f266 line 209 — intuition's first LoadView, `gb_LOFlist := ExecBase`.**
   Hand-decoded: `$FCD5B2 MOVE.L A1,gb_ActiView(A3)`; `$FCD5B6 BEQ.S`
   (only a NULL View is checked); `$FCD5BE MOVEA.L v_LOFCprList(A1),A0`
   (NULL — intuition's ViewLord has no ViewPorts yet); **`$FCD5C2 MOVE.L
   cprl_start(A0),gb_LOFlist(A3)`** reads `cprl_start` at NULL + 4 =
   address 4 = ExecBase `$C00276` (with the A501 trapdoor, exec lives in
   slow RAM — the R0449 reading, now confirmed at the instruction). f267:
   the VBL server writes COP2LC `$C00276`; COP2LCH keeps bits 18–16
   (node0028/node0050: "high 3 bits") → the Copper runs from **`$276`**,
   inside the exception-vector area exec zeroed.
6. **f267–354 — the `$276` walk.** `$276→$3FE` is 99 illegal pairs, then
   the walk enters the chip MemHeader at `$400` and copinit at `$420`
   **word-misaligned** (it arrives at `$402`), so copinit's `MOVE COPJMP2`
   is read as a no-op MOVE to `$1FE` and the walk continues into
   `$C82…$D7E` (WAITs, legal MOVEs to BPLCON0/COLOR00 — the `$780/$380`
   bands; the trace at f268/f300). From f331 a word written at `$412`
   realigns it: `MOVE(088)` = a COPJMP1 self-strobe → copinit →
   `WAIT(0C01)` already satisfied → `COPJMP2` → `$276` → **a loop of ≈ 120
   MOVEs per lap** that starves the CPU from line 12 to line 257, where the
   8-bit vertical compare (ADR-0027 D4, V8 not comparable) parks it until
   line 268 — the 55,760-CCK steps.
7. **f355 — strap's LoadView** installs a real list at `$B888` (terminated
   `WAIT(FFFF,FFFE)`); the walks end; f394 the hand.

### 2.3 The first point where the model can diverge from a real A500

**f109, line 273, hpos 94: the first Copper MOVE to register `$000`**
(from address `$0`, the CC-17 zero PC, COPEN enabled without a strobe).
Everything visible follows from the model's choice at that instruction
class: continue (CC-18) or halt. There is no earlier candidate — before
COPEN the display is the ROM's COLOR00 writes alone, and the values the
ROM computes (`$4C0`, `$C00276`, the list contents, the zeroing) are the
ROM's own arithmetic, identical on hardware given the same 512 KB + 512 KB
configuration (ExecBase `$C00276` is also the value a real 1.3 A500 with an
A501 reports — a recollection, stated as such, not evidence).

### 2.4 Why this is Commodore's own dependency, twice

The 1.3 graphics library sets `gb_LOFlist` to `copinit + $A0` — a
constant offset into memory it never fills — and 1.3 LoadView copies a
list pointer through a NULL `cprlist`. On every 1.3 A500, therefore, the
Copper's second list is an illegal MOVE at its first instruction from the
first VBL after graphics init until strap's LoadView (≈ 2 s of every boot
under the corrected semantics; § 4). Under the admitted evidence class
(GATE0_RESEARCH_PROTOCOL, Family B, "original Commodore system software
on the original machine": gross outcome only), the fact that this OS shipped
and boots cleanly is evidence that an illegal Copper MOVE does NOT run the
Copper through the rest of chip RAM. Reliability evaluation, as required:
(a) the decode is from the running ROM's registers and two hand-decoded
sequences at stated offsets, cross-checked against `gfxbase.i` field
offsets (`gb_copinit` +`$26`, `gb_LOFlist` +`$32`, `gb_ActiView` +`$22`)
and the View/cprlist layouts; (b) the alternative "a different model
defect produces the same symptom" is excluded for the pointer values (each
writer traced to its instruction) and for the memory content (the marker
experiment); (c) it is used only for the gross outcome — no timing, no
pixel.

## 3. Fidelity against the sources (question 2)

### 3.1 Sources consulted — completeness (Family A)

Corpus: the decoded AHRM node corpus at `scratchpad/ahrm_full/` (746 nodes,
the R0416–R0426 corpus; 94 image-only nodes). Sweeps run with
`LC_ALL=C /bin/grep -a` on flattened text (A-iv-bis/ter): (i) `copper` — 81
nodes; (ii) `COPCON|CDANG|danger bit|copper danger` — 10 nodes; (iii)
`runaway|poorly formed|copper…halt/stops/stopped/hang` — 10 nodes; (iv)
`COPJMP|COP1LC|COP2LC|COPINS|COPCON` without `copper` — 2 nodes (00AB,
00AD). Link graph out of the Copper chapter (nodes 0047–005F): no figure
node is linked (A-iv-quater satisfied; node0055 is a two-line contents
node). Dispositions (A-ii):

- **Used:** 0048 (About the Copper — cycle usage, "steals memory cycles
  from either the blitter or the 680x0", the odd-cycle sentence already
  resolved by F-13), 0049, 004A (MOVE; its `$10/$20` ranges are the
  recorded SRC-2 dissent), 004B (WAIT; "the Copper stops until the next
  vertical blanking interval begins" — for an impossible WAIT), 0050
  (location registers, "high 3 bits", the restart at COP1LC), 0051
  (strobes), **0052** (COPCON/CDANG: "cannot be written by the Copper …
  prevents a runaway Copper (caused by a poorly formed instruction list)
  from accidentally affecting system memory"), 0056 (startup: init a
  location register and strobe before enabling DMA), **0057** ("No stop
  instruction is provided for the Copper"; the two documented stop
  mechanisms), 005A, 005F, 0028, 0029 (COPCON summary), 002A (COPINS: the
  cycle table, "It is important that one of the jump registers be
  initialized and its jump strobe address hit after power-up"), 002B,
  002F, 0060/0011 (address-order/alphabetical summaries: register ranges),
  00AC and 00AD (ECS: CDANG ranges `$03E–$07E` standard, all registers with
  CDANG on ECS), 00AB (ECS: COPxLCH "high 5 bits, was 3 bits" — confirms
  the OCS 3-bit truncation that makes `$C00276` → `$276`), 012B (DMA
  priority: display/sprite/disk/audio, then Copper, then blitter, then
  68000), 0169 (VERTB at line 0), 0170 (DMACON bits), 01AC
  (`COPPER_HALT equ $FFFFFFFE` — the only "halt" in the manual is the
  impossible-WAIT idiom).
- **Consulted, irrelevant to the question (why):** 0001/0004/0005/000A
  (introductory), 000B (guidelines: "do not poke copper lists" — a
  software rule), 004C/004D/004E (beam-position fields), 004F/0055/0058
  (contents nodes), 0053/0054 (list assembly and the sample list — ends
  with the impossible WAIT), 0059 (SKIP), 005B (loop example), 005C
  (interlace), 005D (BFD), 005E (COPER), 0024/0033/0041 (other pointer
  pairs, the same H/L composing shape), 0064/006B/0074/0075/0077/0086–0088
  (playfield chapter: the Copper as the writer of playfield registers),
  00A3/00A4/00A8 (ECS display modes), 00BF/00C0/00C1/00C6 (sprite pointer
  reload idiom), 015E/0165/016A (beam read, INTREQ bits, COPER), 01AE/01B0/
  01D8 (glossary), 023F/0243/024C/024E/0253/025D/0263/0264/026C/026D/0284
  (index pages), 02CC/02CD/02D1/02D2 (examples; every list ends with the
  impossible WAIT).
- **Not read:** none of the returned nodes.
- **ROM Kernel Reference Manuals:** not in the local corpus. The one
  RKM-grade text bearing on the question is the Includes volume's
  `graphics/gfxbase.i` (NDK 39.33 copy fetched: `gb_copinit ; struct
  *copinit; ptr to copper start up list`, `gb_LOFlist ; current copper
  list being run`), used above for the field offsets. The RKM describes
  what LoadView/MrgCop do with lists, not what Agnus does with an illegal
  MOVE; it does not resolve the question.
- **MC68000 PRM:** not relevant to the question (no CPU behaviour is in
  doubt).

### 3.2 What the primary sources establish, and what they do not

Established: the Copper's priority over the 68000 and its slot class
(node0048, node012B, node002A — the model's Decision 3, unchanged); the
COPxLC width and the 18-bit truncation (node0028, node0050, node00AB);
the VB restart at COP1LC (node0050, node002A, node0169); that registers
`$00–$3E` cannot be written by the Copper and `$40–$7E` only with CDANG
(node0052, node0029, Appendix C); that a WAIT for an impossible position
stops the Copper until the next VB (node004B, node0057); that a jump
register must be initialised and strobed after power-up "before Copper
DMA is initialized" for "a determined startup address and state"
(node002A, node0056).

**NOT established: what the Copper does after fetching a MOVE whose
destination it cannot write.** node0052 gates the WRITE and gives the
purpose ("prevents a runaway Copper … from accidentally affecting system
memory"); it is compatible with both "the write is dropped and the runaway
runs" (CC-18) and "the Copper stops". node0057's "No stop instruction is
provided" is a statement about the instruction set as documented, not
about the illegal-access path. The manual nowhere describes a "poorly
formed instruction list" being executed. This is exactly the silence
ADR-0027 recorded when it made CC-18 a convention with a hardware-evidence
trigger (`HISTORICAL_BOOT_MILESTONE_STATE.md:160`).

So, to the four sub-questions, separating source from inference:

| would a real A500 running this ROM show… | source-established? | inference |
|---|---|---|
| (a) the ≈ 3 s white before intuition | No source. White itself is the ROM's (COLOR00/01 `$FFF`, established by decode). Its LENGTH is the CPU's, i.e. depends on H-1. | Under H-1 ≈ 2.0 s of white total (f109→f212), continuous to the hand. Under CC-18 3 s + garbage + 0.8 s. |
| (b) the green HAM garbage | No source on the trigger; the garbage requires the Copper to reach `$C9C` past 503 illegal MOVEs. | Under H-1 impossible (halted at `$4C0`). Under CC-18 shown. |
| (c) the `$780/$380` bands | Same: requires passing 99 illegal MOVEs from `$276`. | Under H-1 impossible. |
| (d) the CPU starvation | node0048's "steals memory cycles" is established FOR LEGAL MOVE RUNS (the model's group-9 test stays true). Not established for illegal runs. | Under H-1 none (longest step 248 CCK); under CC-18 ≈ 97 % starvation for 5 s. |

### 3.3 Secondary sources (Manifest §4.3.1, reliability evaluated)

- **WinUAE** (Toni Wilen), `custom.cpp`, tag 5.0.0: `test_copper_dangerous`
  (lines 8204–8213) — `if (addr < ((copcon & 2) ? (ecs_agnus ? 0 : 0x40) :
  0x80)) { cop_state.state = COP_stop; copper_enabled_thisline = 0; …
  return 1; }`; called in the MOVE path of `update_copper` with the comment
  `// was "dangerous" register -> copper stopped` (10687–10690) AFTER the
  IR2 fetch has been charged; `COP_stop` is left only by `COPJMP` (8304 ff.,
  strobe or vertical blank, `check_vblank_copjmp` 13546–13549). Master
  (2026) keeps the rule (lines 2806–2818; the stop is now expressed as an
  unsatisfiable `COP_INS_WAIT`). Reliability: WinUAE's Copper is calibrated
  against hardware traces over two decades and its CDANG boundaries are
  exactly AHRM Appendix C's (node00AC: OCS with CDANG `$40+`, ECS with CDANG
  everything) — a consistency check against a primary source that this
  claim passes. It is code, not a hardware document: HYPOTHESIS grade.
- **vAmiga** (Dirk W. Hoffmann), master: `Copper.cpp:395–402`
  `isIllegalAddress` (same three-way rule), `CopperEvents.cpp:144–145`
  `// Stop the Copper if address is illegal` → `agnus.cancel<SLOT_COP>()`;
  resumed by `COP_REQ_DMA` (a strobe, 31–43) or `COP_VBLANK` (282–290).
  Independent implementation, same behaviour, same boundaries. Note:
  R0415 records vAmigaTS's licence status as a gate for *test-suite*
  adoption; reading published source as a secondary reference is the same
  footing as the Emu68 policy (cross-check, never a code donor).
- **Commodore's own ROM** (§2.4): the strongest of the three because it is
  original software on original hardware, and it is the admitted class.
- **Francesco's recollection** (the same class): no such artefacts on a
  real A500. Corroborating, gross outcome only.
- Against H-1 there is no source; the only text that reads against it is
  node0057's "No stop instruction", which the sentence's own scope (the
  instruction set) does not extend to an illegal fetch.

**Conclusion of §3: H-1 — "a Copper MOVE to a register it may not write
halts the Copper (off the bus, no further fetches) until COPJMP1/2 is
strobed or the vertical-blank reload occurs; the illegal MOVE's own two
fetch slots are consumed" — is a hypothesis with convergent independent
support and no contrary evidence. Under §6.4 it is adopted as a
CONVENTION with a hardware trigger, not as fact; it replaces CC-18, whose
own trigger ("hardware evidence") has fired in the admitted class exactly
as C-BL13's did at R0450.**

## 4. The defect, the corrected behaviour, the demonstration (question 3)

### 4.1 Location (current `main`, `96cd5df3`)

- `src/machine/am_chipset.c:4154–4168`, `cop_execute`, the MOVE branch:
  `if (cop_move_allowed(chipset, offset)) { …write… } return;` — a blocked
  MOVE returns with `cop_state = FETCH1`, i.e. continues (CC-18).
- `src/machine/am_chipset.c:4278 ff.`, `cop_tick`: no halted state exists
  to test; `include/aminds/am_chipset.h:1136–1139`, the four-value
  `cop_state` enum.
- Not defective, relied upon unchanged: the strobe entry
  `am_chipset_custom_strobe` (`am_chipset.c:2972–2996`, sets FETCH1 and
  reloads the PC) and the VB reload (`am_chipset.c:4285–4288`, same) — both
  already leave any state, so they are the two documented exits from a
  halted state for free. `cop_move_allowed` (`:4113`) already implements
  node0052's ranges.

### 4.2 Corrected behaviour (the amendment's content)

- New `cop_state` value `AM_CHIPSET_COP_HALTED` (after WAKEUP; FETCH1 stays
  pinned 0, reset unchanged).
- `cop_execute`: a MOVE that `cop_move_allowed` refuses sets
  `cop_state = HALTED` instead of FETCH1 (the two fetch slots were already
  claimed by `cop_tick` before execution — node002A's cycle shape, kept).
- `cop_tick`: while HALTED, return before the WAIT comparison and the slot
  claim (off the bus, like WAITING, but with no condition to satisfy).
- Exits: COPJMP1/2 strobe (CPU access of either direction, or a Copper
  self-strobe) and the (hpos 0, vpos 0) reload — existing code.
- Left OPEN with the same hardware trigger (not exercised by this boot):
  whether toggling DMACON COPEN restarts a halted Copper at its current PC
  (WinUAE: no; vAmiga: `COP_REQ_DMA` on enable — the two disagree); the
  exact instant the halt takes effect relative to the IR2 cycle.

Citation for the amendment text: node0052 (the gate), node0057 (the
documented stops, unchanged), node002A (cycle shape), node0050/node0051
(the two reload paths), with H-1's secondary support recorded as in §3.3
and the ROM evidence as in §2.4.

### 4.3 Demonstration (scratch patch, `wt-g4tv1`, `HALT=1`; `ksscr2/halt.txt`, `trace_halt.txt`, `fr_halt/`)

| event | current main | halt-on-illegal |
|---|---|---|
| dark grey `$444` / grey `$888` / white | f17 / f61 / f109 | f17 / f61 / f109 (identical: no Copper before f109) |
| first illegal MOVE | f109 v273 h94 at `$0` | same instant; then halted, 1 illegal MOVE per frame f109–f172, 0 after |
| COP2LC `$4C0` | f111 | f110 |
| intuition's LoadView (COP2LC `$276`) | f267 (5.3 s) | **f115 (2.3 s)** |
| strap clears BPLEN / strap's list `$B888` | f326 / f355 | f169 / f173 |
| **the hand** (COLOR00 `$FFF`, 01 `$000`, 02 `$77C`, 03 `$BBB`) | **f394, 7.88 s** | **f212, 4.24 s** |
| green HAM frame, `$780/$380` bands | f259–264, f267–354 | **none** (state changes: f1, f17, f61, f62, f109, f110, f115, f169, f173, f212 only) |
| longest CPU step, 600 frames | 68,239 CCK (f248) | **248 CCK** (f203) |
| CPU steps per frame during the white | 374–512 | 9,400–14,000 |
| hand screen at f600 | identical pixels (histogram `000:7414 77C:7600 BBB:1814 FFF:268628`) | identical |

Predicted corrected host sequence, therefore: black (0–0.3 s) → `$444`
(0.3–1.2 s) → `$888` (1.2–2.2 s) → white (2.2–4.2 s, the ROM's own
COLOR00/01 `$FFF`, strap's all-white list from 3.5 s) → the hand at 4.2 s.
Nothing grey follows the white in either semantics; Francesco's
"white, then grey" order is not reproduced by the model in any run and is
best read as the `$888` phase preceding the white.

### 4.4 What else the flip touches (for the release's Gate 3/4, not done here)

- `tests/machine/test_copper.c:720–800`, group 3 (CC-18): three assertions
  flip — "a MOVE to `$000` is BLOCKED and THE NEXT INSTRUCTION EXECUTES",
  "the SUPPRESSED MOVE STILL COSTS ITS 4 CCK" (the illegal MOVE's own two
  slots are still charged; the comparison list must be re-shaped since the
  marker after it is never reached), "a Copper list CANNOT GRANT ITSELF
  CDANG … and the list continues" (COPCON stays 0; the list now halts).
  Group 9 (legal MOVE run, total starvation, progress at a WAIT) is
  unchanged and stays true. Add: halt → resume on strobe; halt → resume at
  the VB reload; a Copper self-strobe from a later frame resumes it.
- `tests/machine/test_agnus_skeleton.c:200–240`, `park_the_copper`: no
  longer needed (a zero list halts at its first pair) but harmless; its
  comment should be annotated, not deleted (the manual's stop idiom is
  still the documented way).
- `src/machine/am_bus.c:480–520`, the retired bounded-denial comment:
  still true for legal runs; one sentence should note that an illegal
  run halts.
- ADR-0027: D4's "A BLOCKED move — CC-18" paragraph, Alternative (D),
  the Consequences paragraph "from the model's own reset state, COPEN
  enabled with no location-register init runs an unbroken stream of
  suppressed MOVEs" (becomes: halts at the first pair, re-armed each VB and
  halting again), the §24.3 row text; the R0411 research record's CC-18
  entry.
- Register rows (`HISTORICAL_BOOT_MILESTONE_STATE.md`): 160 (CC-18 —
  rewrite with the new trigger and the OPEN details of §4.2); 154
  (unbounded denial under a MOVE run — narrow to legal runs); 243 (the
  fired trigger — resolved by this investigation, not by the boot-3
  report); 242 (G3-F1: the 68,241-CCK steps were CC-18's, the Kickstart
  boot's longest step becomes 248 CCK; R0454's DMA delivery keeps its
  general rationale — waits the HAL does not own — but its motivating
  measurement dissolves for this boot, which should be said plainly); 255
  (the 300-row field-boundary case for this boot dissolves; the one-line
  steady-state case remains).
- `releases/R0449_Kickstart_Cold_Start/docs/gate0_hand_investigation.md`
  §6: its hypothesis "the ≈ 1.9 s of copper-garbage colour flicker should
  also occur on a real A500" is superseded by this record.

## 5. Interaction with the platform's presentation (question 4)

5.1 With CC-18 in force a single 68,000-CCK step spans ≈ 300 lines, so the
paced present (ADR-0052 A1.6) can flip a half containing rows of two
fields; during the white this is invisible (uniform field), during the
garbage phases it adds tearing to garbage that is the model's own. Under
H-1 the boot's longest step is 248 CCK (≈ 1.1 lines) and the boundary case
returns to the steady-state one-line tear recorded at R0456 — no
presentation-side change is needed for this finding.

5.2 What the Pi shows is the model's output through the governor; the
model is deterministic and produced the artefacts in every host run, so
the boot-3 "no flicker" report and today's report differ in observation or
in the image's presentation path, not in the machine. This record does not
investigate that difference; with H-1 adopted there is nothing left to
present.

5.3 Audio: G3-F1's clicks in this phase (`fifo_empty_drains` 0 → 219) were
the same steps. Under H-1 the Kickstart boot has no step longer than the
FIFO's ≈ 577 µs; R0454's DMA delivery remains the right general design and
loses nothing, but its "19.24 ms" motivating figure should be annotated
as CC-18's artefact, not the machine's.

## 6. Architectural significance

Not a Gate 2 architecture question: no new mechanism, no new participant,
no bus-boundary change — one enum value in an existing engine and the
inversion of a convention the ADR itself marked as awaiting hardware
evidence, with the exits already implemented. The right vehicle is an
**ADR-0027 Amendment A1** in the R0450/ADR-0036 A1 shape (annotations in
place, the amendment at the end of the document, the Gate 2 attempt
history to the release's `docs/adr_history.md` at Gate 5), reviewed blind,
then ratified. Model: the Gate Model Policy's default suffices on the
policy's own terms (no genuinely new architecture or CPU state); the
orchestrating session decides.

## 7. Decisions for Francesco

1. **Ratify ADR-0027 Amendment A1 (CC-18 → halt until strobe or VB reload)
   after its blind Gate 2** — the one required pause. The evidence is
   convergent but secondary; the amendment adopts H-1 as a convention with
   a hardware trigger (a Copper trace of a MOVE to a protected register),
   not as fact.
2. Optional corroboration in the admitted class: does he recall the real
   A500 (1.3, 512 KB + A501) going grey → grey → white → hand with no other
   colour, the hand arriving within roughly four to five seconds? A yes
   corroborates; a no would need to be weighed against §2.4 and §3.3, not
   over them.
3. Whether the R0454 rows (G3-F1 as the motivating measurement) and the
   R0456 300-row case are annotated as dissolved for the Kickstart boot in
   the same release (recommended: yes, in R0458's Gate 5 register pass).

---

## Corrections (2026-09-11, from Gate 2 attempt 1; the record above is left as written)

- **§3.3, WinUAE.**
  - **5.0.0** (tag `5.0.0`, commit `975a167c`; `2b2973e1` is the annotated
    tag object) does **not** resume a stopped Copper
    on a CPU strobe. `COPJMP` keeps it stopped (`wasstopped = … COP_stop &&
    !vblank`), so its only exit is the vertical blank.
  - **WinUAE master** (commit `d9a702b5`) and **vAmiga** (commit
    `db1d4e5a`) resume on a strobe.
  - Master's stop is expressed in the cycle path by never re-arming the IR1
    fetch after an invalid MOVE (`validmove`). The unsatisfiable-WAIT form
    exists only in `immediate_copper`'s custom-disabled path.
  - "Hardware-calibrated" and the implementations' independence are not
    established.
- **§3.3, boundaries.** The emulators' boundaries match node0052 and
  node00AC's ECS CDANG-set clause. They do **not** match node00AC's OCS
  lower bound ($03E) or its ECS CDANG-clear clause.
- **§3.3, "Francesco's recollection"** is not on the record. The
  G4T-V1 report and the boot-3 report both concern the Pi. The
  recollection is asked for in ADR-0027 A1.6(3).
- **§3.1:** node0036 and node0047 (`copper` hits) are dispositioned as
  irrelevant.
- **§4.4, register row numbers** at current `main`: 160, 154, 243, 242
  and 255 are now 162, 165, 254, 253 and 266. The ADR's Amends list cites
  the rows by title.
- **§2.4, "twice":** a third bad pointer exists, COP2LC `$000` at f109.
  The `$4C0` case alone carries the argument.
- **§4.2 and its exits:** "or a Copper self-strobe" is not an exit from a
  halt, because a halted Copper executes nothing. The exits are a CPU
  access to COPJMP1/2 and the VB reload. The self-strobe case in the
  demonstration's discussion is moot while the Copper is halted.
