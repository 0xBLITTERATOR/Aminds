# R0529 — Independent Components: the disk swap as an event in Amiga time (R-IC-SWAPTIME, R-IC-DISKPC)

**Model in force for this step: Sonnet** (Sonnet 5.5, `claude-sonnet-5-5`; Gate Model Policy default). **Gate 0 opened and done 2026-10-04.** Research only: no `src/`, `include/`, `tests/`, `tools/`, ADR, Manifest or Roadmap edit; `reference/` untouched; nothing committed; logs in `logs/r0529_*`. Release number R0529 (R0526–R0528 are the milestone plan's Denise, Paula and presentation and are not used). Tree: HEAD `039fb8b3`; `src/`, `include/`, `tools/` are R0525's frozen `1a040dfa`. Full evidence, sweeps with their dispositions and the checked citations: `docs/gate0_research.md` (**S1–S11**); three disclosed scratch experiments in `docs/gate0_scratch/` (**X1** the drive model, **X2** Kickstart 1.3's own trackdisk in Amiga time, **X3** Kickstart 1.3 as the guest of a swap).

**The defect** (register row R-IC-SWAPTIME, `INDEPENDENT_COMPONENTS_MILESTONE_STATE.md:121`, found at R0525's sitting, `releases/R0525_Disk_Image_IO/docs/gate4_board_sitting.md`, Part B): the board's disk swap (Ctrl + Left-Amiga + Left-Alt; `am_disk_select.h`; `ks_disk_swap`, `main.c:2288-2360`, since R0479) exchanges the diskette in **zero Amiga time**: eject → write-through → SD load (≈ 0.71 s of host time, `main.c` log `stop=708038us`…) → insert, inside one field boundary. A guest write that was in flight, or sitting in trackdisk's RAM track buffer, or issued later by a guest that never noticed, lands on **the diskette that is in the drive at that moment — the incoming one**.

## Result

1. **The defect is reproduced on the host, by hashes, three ways, and it is wider than the sitting showed (S3, S4).** X1 (drive model, two synthetic diskettes): a write of sectors 7 and 8 crosses to the incoming diskette (`bbbbbbbGGbb`, A loses it) when the eject falls **within the first two words** of the write, or — with certainty — when the buffered track is written **after** the swap; a mid-write eject splits it (S1b) or loses one sector (S1c); an idle swap changes nothing (S3). X3 (**real Kickstart 1.3** as the guest, a scratch `Wb13_1` that writes four files, a game image as the incoming diskette): a zero-time swap during the guest's write bursts put **9, 6, 3** sectors on the incoming diskette (**8, 6, 3 byte-identical to what the guest wrote to A**), and a swap *between* bursts let the guest's **later** writes (root and bitmap blocks of the outgoing volume) land on it — because **in zero Amiga time the change can be invisible to the guest**: any head step before it samples `CHNG*` clears the latch (Table 8-5).
2. **Which cause hit the sitting [inferred]: the buffered track (b), not an in-flight DMA (a).** `logs/r0525_B.log:119`, the last status before the first swap: motor on, cylinder 54, side 0, **DMA not armed**; both whole sectors (1195, 1196 = cylinder 54, side 0, sectors 7, 8) of a two-sector write landed on `MonkIsla.adf`. That signature is certain for (b) (X1/S2) and has about a 0.2 % chance for (a) (the eject would have to fall in the first 224 colour clocks of the transfer). Both are real; the fix covers both.
3. **What a real A500 does (S2).** Sourced: a removal drives `DSKCHANGE*` low and it stays low until a diskette is inserted **and** a step pulse arrives (AHRM node018F; node0110, node01AA); `RDY*` with the motor on means a diskette is installed and up to speed (node0110); trackdisk keeps a change counter incremented on every insertion and removal, enhanced requests with an old count fail with `TDERR_DiskChange`, `TD_CHANGESTATE` says whether a disk is present, `ETD_UPDATE` "checks for diskchange" (RKRM node00F0, node00DE, node00EC, Autodocs node0521); and the procedure the documentation gives the **user** is *"it is safe to remove a disk if, and only if, the motor is off"* (node00E7). **Not in any of the 6,728 nodes: how often trackdisk, DOS or Intuition looks for a change, and what a write with no diskette does** (S1.2, S2.2). Both are marked unknown, not derived.
4. **The faithful Amiga-native mechanism is option A: the drive is empty for N fields of Amiga time (S5).** It is the hardware's own sequence of states, uses machinery the model already has (X1/S4 and X3/E need **no model change**), and removes the crossing: in X3, **every interval of 12 fields or more crossed nothing** (3 fields still crossed). B (wait for the motor to stop) is the user's documented *procedure*, not a mechanism; as code it is an interlock no Amiga has, it needs a published motor state and an unsourced bound, and it does **not** cover the third path. Recommended: **A alone**; B stays the sitting sheet's instruction. The choice is Francesco's (Q1).
5. **The interval cannot be "derived from the documented detection period": there is none.** What the evidence supports is a **floor**: X2 measured Kickstart 1.3's own idle poll of DF0 at **exactly 25 fields (0.50 s)** on the model, so an interval of **26 fields or more** always contains a poll [inferred; the ROM on the model is **not** original-hardware evidence]. Above the floor the value is a **convention (C-SW1)**: what a hand takes is in no source, and Francesco's own recollection is the admitted evidence class. Recommended, labelled as such: **100 fields (2.0 s)** (Q2). The tests sweep every N ≥ 26, so none depends on the value.
6. **A numbered ADR, not an amendment (S6).** What the guest observes changes (the drive is empty, `CHNG*`/`RDY*`/`TD_CHANGESTATE`/the in-flight write behave as S2 says), at a HAL boundary: Manifest §6.3. **ADR-0071** (the next free number; ADR-0068 A2 names it only hypothetically for a change that was not made). It amends the *usage* of ADR-0061 D6 (the model is untouched), ADR-0059 A3.2 (6)'s swap order (the insert moves) and ADR-0068 A2.D5's four calls, and restates R-0070-SWAP.
7. **Gates 2 and 3 do not escalate (Gate Model Policy rule 13).** The guest-visible machinery already exists and is tested; the new part is a counter in a HAL driver (a portable unit, host-testable) and possibly a published bit — R0524's and R0525's pattern, no new CPU or machine state, `src/machine/` untouched. **Sonnet for every Gate**, with the **independent blind Gate 2** Francesco requires; the re-decision trigger is recorded (S6).
8. **Fit with R0525's A2 (S6).** The lend lasts across fields (safe: the machine half never reads a lent buffer, `am_disk_io.c:58-67`); persist-before-load and the refusal when sectors are outstanding run at the gesture exactly as today; nothing is written to any file while the drive is empty; the 0.71 s load stays at the gesture (R-IC-DISKSTOP and Decision 2 unchanged); the interval is counted in **boundaries the driver counts**, not in `timing.frame`, which /KBRST rewinds. ADR-0070's hash image keeps refusing the swap (R-0070-SWAP), and the exporter needs **no change**: a swap with an interval is two scripted events, `F disk eject` and `F+N disk insert`.
9. **Not this defect, found on the way:** R0525's log shows **nine** swaps in about 55 s (eight in 12 s) against Francesco's three gestures; the console lines carry no field number. Recorded as R-SW-BURST for Gate 1's instrumentation; not investigated (§28.3).

## What this release will do

1. **ADR-0071** (Gate 1): the swap as two machine-facing steps at two field boundaries; the interval's floor and value; the persistence statement's new lines; the exporter's two-event form; the alternatives of S5; the register.
2. A **portable HAL unit** for the swap's sequencing (the pending insert, its countdown in driver-counted boundaries, the cancel and refuse paths), card side injected, so the host tests drive the **real machine** and a fake card (S7); `ks_disk_swap` keeps its name and guard and calls it; the hash image still refuses the gesture; **no change to `src/machine/`, `am_storage_*`, the exporter or `am_disk_select`**.
3. Console lines for both events, with the field count each was applied at, in a form a script can copy (`F:0 disk eject`, `F+N:0 disk insert name`) — and the gesture's own field, to settle R-SW-BURST.
4. This release's own `tests/host/` (never another release's file): T-X, T-SEQ, the differential T-DIFF against HEAD's swap for the scenarios with nothing in flight, and the Gate 4 host instrument T-ROM (S7); extensions of `tests/check_component_observation.sh` and the two boot-image guards, amended where they live.
5. **One sitting** (below) that also carries R-IC-DISKPC.

**Not in this release (Smallest Correct Change):** the motor interlock (unless Q1 asks for it); the swap in the hash image and the comparison of swaps (R-0070-SWAP); the exporter's single-event insert (R-SW-EXP, documented); the second buffer, the two-file storage unit, the sliced load (R-IC-DISKSTOP); the burst's cause (R-SW-BURST, only its instrumentation).

## Gate 0 findings (2026-10-04)

- **G1 — today's sequence has no Amiga time in it** (S3): `am_drive_eject` (`am_drive.c:1056-1070`) and `_insert` (`:1023-1053`) are called in one boundary; the load's 0.71 s is host time.
- **G2 — in flight (a)**: the eject decodes the sectors wholly inside the run; the controller finishes the write; after the insert the drive stores the remaining words into the **new** diskette's resynthesised track and decodes every sector wholly inside the new run into it (`:511-545`, `:432-475`; the track number is checked against the buffer, not the diskette, `:369-373`). X1/S1.
- **G3 — buffered (b)**: trackdisk's RAM buffer is invisible to the swap; its next write goes to the incoming diskette. X1/S2; the sitting's signature.
- **G4 — the change can be invisible**: the latch is set by the eject but cleared by the next step with a diskette present; a guest that steps before it samples never sees a removal. X3/Z(k=14, 40).
- **G5 — idle is harmless and noticed**: X1/S3 no sector changes; X2/T=0 the ROM noticed at +6 fields via the latch.
- **G6 — an empty drive is already modelled and tested**: `chng` set, `RDY*` high, the write completes into nothing (`DSKBLK` raised), reads wait (ADR-0061 D4.2, I-DM5; X1/S4–S5).
- **G7 — the ROM's idle poll is 25 fields** (X2), the only quantity the interval's floor rests on; **no hardware figure exists** (S1.2).
- **G8 — the load can stay at the gesture**: the storage unit's single record forces eject → persist → load (A2 Context 5); moving only the insert changes nothing about the card.
- **G9 — `src/machine/` does not change**, so the Oracle (ε = 0, two runs identical) cannot move and cannot see this (R-IC-ORACLE).
- **G10 — the exporter already expresses the two events**; its single-event insert is a zero-time swap by construction (`refexport.c:256-266`).
- **G11 — R0525's sitting put Francesco's originals on the card** (`ORIGINAL_Wb13_1.adf` is in the catalogue, `logs/r0525_B.log:147`); the next sitting must not.

## Positions the ADR starts from (outline; the full text is Gate 1's)

*ADR-0071 — The disk swap as an event in Amiga time.* Status at Gate 1: proposed; ratification Francesco's (§6.3).

- **P1 Decision.** A swap is two machine-facing steps at two field boundaries, N field-closing boundaries apart: the **eject** at the gesture's boundary (as today), the **insert** at the boundary N later. In between the drive is empty — the existing state (ADR-0061 D3.5, D4.2, D6).
- **P2 The interval.** N ≥ 26 (the floor, S5); the value is Francesco's (Q2), recorded as convention **C-SW1** with a trigger. Counted in boundaries the driver counts, never in `timing.frame` (A2.D4's reason).
- **P3 Order at the gesture, unchanged:** eject (decode, publish, lend) → persist → refuse-and-reinsert if anything is outstanding → load (the 0.71 s stop, unchanged) → **no insert**; the insert is due at +N, with no stop.
- **P4 Outcomes.** A refused eject: the diskette stays in. A refused swap (sectors outstanding): reinsert, today's. A failed load: the drive is left empty and the pending insert is cancelled (today's outcome). A refused insert at +N: the drive stays empty, printed.
- **P5 A gesture during the interval** is **refused with a print**, not queued: the incoming diskette is "in hand" (Q3).
- **P6 /KBRST during the interval:** the countdown continues (a reset moves no diskette; the machine boots to an empty drive and finds the diskette when it arrives, as a real Amiga would).
- **P7 The in-flight write** is **lost from the outgoing diskette as on hardware** (the sectors wholly decoded before the eject are kept; never torn, never reaching the incoming one); G8 of A2.D6 gains this line; G1–G7 unchanged; **G9 (new): nothing is written to any file while the drive is empty.**
- **P8 The lend** extends across fields; invariants I1, I2, I6 of A2 are re-checked by T-SEQ and the check's rows.
- **P9 Exporter and logs:** no exporter change; the board prints both events with the field each was applied at, copy-ready as script lines; the ADR documents that a single-event `disk insert` over a present diskette is a zero-time swap by the script's choice (R-SW-EXP).
- **P10 The hash image** keeps refusing the swap (ADR-0070 D1); R-0070-SWAP restated: the comparison of swaps is the two-event form.
- **P11 Where it lives:** a portable HAL unit, `ks_disk_swap` calling it; its members owner-tagged, and the check's rows extended; nothing outside `src/hal` and the check/guards changes.
- **P12 B (the motor interlock)** is **not** in the decision unless Q1 asks for it; then it needs a published motor state (a new member of A2's published set or a machine-facing read) and a bound, both to be argued at Gate 2.
- **Alternatives for the ADR:** B alone; C; the status quo with a documentation warning; a **model-level scheduled insert** (a machine-owned timed event: the machine would own host policy, rejected for the same reason as the write tap in A2); a **host wall-clock** interval (not deterministic, §4.4); pulsing `DSKCHANGE` without emptying the drive (invented hardware behaviour, §6.4).

## The Gate Model Policy decision (rule 10: once, here)

**Sonnet for Gates 0–5; no escalation of Gate 2 or Gate 3.** Why, in S6. The independent blind Gate 2 stands. **Recorded re-decision trigger:** a finding that the design needs a *machine* change or changes the meaning of the guest-visible states returns to Francesco and may escalate that finding only (rule 13, second bullet; rule 14).

## The evidence plan (S7)

| | what | owner / where |
|---|---|---|
| **T-X** (host) | X1's cases as absolute-expectation tests against the model: today's zero-time sequence **crosses** (`bbbbbbbGGbb`, S1a/S2; the characterisation the instrument keeps) and an empty interval of **every N from 26 to 120** does **not**, with the write in flight at three offsets and buffered, the **phase swept**; `DSKBLK` with an empty drive; the sense nibble (`7`, `E`, `6`, `7`) | `releases/R0529…/tests/host/` |
| **T-SEQ** (host) | the new unit against the real machine and a fake card: eject at F and insert at exactly F+N; refused eject / refused swap / failed load / refused insert; a second gesture; /KBRST in the interval; nothing written to the card while empty; **T-DIFF against HEAD's swap** where nothing is in flight (same writes, loads, counters), and, where a write is, the **intended** difference only | same |
| **T-ROM** (Gate 4 host instrument, ~2 min, not ctest) | X3 through the real unit (crossing 0 for every N ≥ 26), X2's 25-field pin re-measured on the committed tree | `docs/gate4/` |
| **Oracle** (blind) | `acceptance.sh`: ε = 0, two runs identical on the three titles — recorded as **not evidence for this release** | R0517's instrument |
| **Structure** | `check_component_observation.sh` rows for the new unit, the two boot-image guards amended where they live, a mutation runner for the new rows, `verify` 0 `[FAIL]`, both images 40/0 | as R0524/R0525 |
| **Board** | the sitting below | Francesco |

## The sitting (outline; the Italian run sheet is written at Gate 4)

**One kernel** (`r0529-bench`, the bench image; the hash image refuses swaps), **one capture**, about 12 minutes. It carries **R-IC-DISKPC**, with the **power cycle first** and **no swap right after a write** until the steps that do not need one have passed; the one step that does is **last, optional, and on sacrificial copies only** (Q4).

**Connections, power and grounds (as R0522/R0525's sitting sheets, `NEXT_BENCH_SITTING.md` §000000):** Pico GP0 (pin 1) → Pi GPIO15 (pin 10); common grounds Pico pin 3, Pi pin 6 and the adapter's ground; the adapter's RX wire on Pi GPIO14 (pin 8); the Pico with the normal firmware `build-rp2040/aminds_kbd.uf2` (`b7de1f53…`); the Pi from its own supply, the Pico from the Pi. **Preconditions with their gestures:** the keyboard is on the Pico *before* power is applied; the capture is open *before* power (`stty -F /dev/ttyUSB0 115200 raw -echo; cat /dev/ttyUSB0 | tee /home/francesco/projects/Aminds/logs/r0529_B.log`) and stays open through the power cycle; **the card's `/aminds/disks/` holds exactly two files**, both **copies**: `wbtest.adf` (a fresh copy of `Wb13_1.adf`, the boot disk) and `swapb.adf` (a copy of a non-DOS game image, so a crossing is unmistakable) — **no original is on the card** (R0525's card held `ORIGINAL_Wb13_1.adf`); the Windows-left key must reach the Pico (R0525's first Part A capture never delivered the Amiga keys): **the first swap gesture's console line is the check — if no `disk change requested` line appears within 3 seconds, do not repeat the gesture more than once and tell me.**

1. Power on; Workbench boots from `wbtest.adf`; open a Shell as in the September write sittings (mouse to open it, then keyboard).
2. `makedir df0:A`; wait until the status line shows `dsk=m0` (motor stopped) and 10 seconds more. `makedir df0:B`; same wait.
3. **Power off, power on** (capture stays open). Reopen the Shell, `dir df0:` — **A and B must be there** (R-IC-DISKPC).
4. `makedir df0:C`; wait for `dsk=m0`. **Swap gesture once** (Ctrl + Left-Windows + Left-Alt). Expect `disk change requested: swapb.adf`, `eject at field N`, `loaded … stop=…us`, `insert at field N+100`. The Shell must notice the change (the drive is empty for 2 s). Wait for the insert line.
5. **Swap gesture once more**: `wbtest.adf` returns (two files: one gesture each way). `dir df0:` — A, B and C.
6. *Optional, last:* `makedir df0:D` and, as soon as the prompt returns, the gesture (light on). Expect the same lines. After the return, `dir df0:` may or may not show D (a write in flight at the eject is lost, as on a real Amiga); **`swapb.adf` must be unchanged**.
7. Close the capture. Copy the card's `wbtest.adf` and `swapb.adf` to the PC; I compare hashes (no content in evidence): `swapb.adf` equal to its source copy's; `wbtest.adf` holding A, B, C.

## Gates

| gate | state |
|---|---|
| 0 | **DONE 2026-10-04** — the findings and positions above; `docs/gate0_research.md` (S1–S11), `docs/gate0_scratch/` (X1–X3, the corpus sweeps, 23 pinned nodes, `check_quotes.py`: 31/0), logs `logs/r0529_*` |
| 1 | next (Sonnet): ADR-0071 draft (P1–P12, alternatives, register), the spec for the sequencer unit, T-X/T-SEQ/T-DIFF/T-ROM and the check rows, the sitting sheet in Italian |
| 2 | independent blind review (Sonnet default, no escalation); ratification **Francesco's** (§6.3) |
| 3 | implementation and tests as above; T-DIFF is an acceptance obligation, not an argument |
| 4 | host: T-ROM, Oracle ε = 0, `verify`, images 40/0; **board: Francesco's sitting** |
| 5 | freeze; R-IC-SWAPTIME and R-IC-DISKPC close if T-X, T-SEQ, T-ROM and the sitting hold |

## Register rows

| row | action here |
|---|---|
| **R-IC-SWAPTIME** | owned here; closes at the freeze |
| **R-IC-DISKPC** | owned by this release's sitting (step 3) |
| **R-0070-SWAP** | restated: the two-event form; owner the milestone; trigger a title that needs a second disk or the first sitting that wants a swap compared |
| **C-SW1** (new) | the interval's value above the 26-field floor; owner Francesco; trigger a title or a hardware observation needing another value |
| **R-SW-POLL** (new) | the 25-field idle poll is the ROM's on the model, not hardware evidence; trigger a real-A500 observation or another Kickstart |
| **R-SW-WRITE-EMPTY** (new) | a write with no diskette completes and raises `DSKBLK` (ADR-0061 D4.2) is an interpretation; trigger hardware evidence |
| **R-SW-EXP** (new) | the exporter's single-event insert over a present diskette is a zero-time swap by the script's choice; trigger a script that uses it |
| **R-SW-BURST** (new) | nine swaps against three gestures in R0525's log, unexplained; owner Gate 1's instrumentation; trigger a log with two swaps inside an interval |
| **R-SW-LOSS** (new) | an in-flight write at the eject is lost, as on hardware; disclosed in G8; Francesco's if he wants B (Q1) |
| R-IC-DISKSTOP, R-IC-DISKCORE, R-IC-ADFSIZE, R-IC-DISKBOARD, R-IC-ORACLE | unchanged |

## Questions (genuinely Francesco's; none blocks Gate 1's drafting of A)

- **Q1 — Which mechanism is the faithful one, and do you also want the motor interlock?** *Explanation:* a real Amiga lets you pull a diskette at any moment; the diskette is simply out for a while and the machine sees it (A). The Amiga's own manual tells the **user** to remove a diskette only when the light is off (B) — that is a rule for the person, not something the machine enforces. **Recommended: A alone**, and the sitting sheet tells you to wait for the light, as the manual does. With A, a swap pressed while a write is in flight **loses that write** (it never reaches the other diskette or the card, and the card is never given half a sector). If you want the machine to protect you from that — wait for the motor to stop before swapping — that is B/C: it needs a motor signal published to the swap code and a limit on the wait (a guest that never stops its motor would otherwise wait for ever, and no manual gives the limit), and it is **not** a real-Amiga behaviour.
- **Q2 — How long is the drive empty?** *Explanation:* no manual says how often the Amiga looks for a disk change. Measured on the model, Kickstart 1.3 looks every **0.5 s** when idle, so anything below **0.52 s** may not be seen at all; above that the number is a convention. **Recommended: 2.0 s (100 fields).** Your own memory of how long a real swap takes on your A500 is the evidence the project admits for this; tell me a figure and it replaces the recommendation.
- **Q3 — A gesture while the drive is empty:** ignored with a message (**recommended**: the new diskette is already in your hand) or remembered and done after the insert?
- **Q4 — May the sitting end with the immediate-swap step (6)?** *Explanation:* it is the one test that shows A working under pressure, and it is safe only because both files on the card are copies; if you would rather not run it, steps 1–5 already carry R-IC-DISKPC and the main proof, and R-SW-LOSS stays untested on the board.
