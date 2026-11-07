# R0551 - specification: BPLCON1's scroll is a delayed load (ADR-0037 Amendment A1, Gate 1, revision 3)

**Model in force: Sonnet 5.5** (`claude-sonnet-5-5`), the Gate Model Policy default for Gate 1 (his Q5 (a)); no deviation. **Normative above this file:** Manifest v2.1, ADR-0037 with Amendment A1 (`docs/adr_0037_a1.md`, revision 2, **not ratified**: it waits for `docs/domande_ratifica.md` and for the blind Gate 2 on Opus, attempt 2), and ADR-0023 A1 (base plus patch). **His words, verbatim, 2026-11-02:** "R0551: Q1 a; Q2 a; Q3 a; Q4 a; Q5 a; Q6 a; Q7 a; Q8 a". **His word on the extended evidence, verbatim: "a"** (`docs/q_domande.md`, "Q2 estesa"). **Evidence grade of the model: HYPOTHESIS-GRADE** (`docs/gate1_photographs.md`, `docs/gate1_photographs_extended.md`). **Revision 2 (the Gate 1 revision answering the blind review's C1-C11):** the rule of removal and "lost" is one rule (R2); the stale cut is 68; the identity is narrowed; the layout is decided; cases and mutants are added; R4's stop is extended. **Revision 3 (the second Gate 1 revision, 2026-11-02, Model in force: Sonnet 5.5; words and two added cases, answering the second review's C12-C20):** T-STALE-EDGE and T-DROP-TWO with M12b, M14 and M14b are added (section 1 R3, section 2), measured on the scratch instrument; the stale rule is worded by period and by resolution; the Italian run-sheet draft's R4/R5 stops are fixed (8.5); `den_sr_left` is an explicit Gate 3 item (section 3); the offset evidence is restated (section 9). **The model's form and offset did not change.** Manifest 31.3: specifications exist (this file), requirements are clear (section 1), validation criteria are defined (sections 2, 6, 7, 9).

**Nothing in `src/`, `include/`, `tests/`, `tools/`, `docs/adr/` or `reference/` has been changed; the board was never touched.** The scratch instrument that produced the numbers below is `docs/gate1_scratch/` (an `.inc` that replaces `den_shift_cck` in both trees, plus the executable form of the model). **What it is and is not (N9): the numbers of sections 1 and 2 about pixels and about which case a mutant kills can be regenerated from it; it is NOT the spec in two places - it keeps `den_hist` written (its tap is the old tail of the step) and its state in static variables outside `am_denise_t` - so it says nothing about D7-A1's quiescence predicate or about the layout; those, and the kills on the real code, are Gate 3's and Gate 4's to measure.**

## 1. The rule, as code will read it

The Denise step (`den_shift_cck`, both trees) works on hires periods u (four per colour clock). Per plane parity P (P = 0: planes 1, 3, 5, delay PF1H = BPLCON1 bits 3-0; P = 1: planes 2, 4, 6, delay PF2H = bits 7-4, F-DN3) the state is:

- **the pending words:** up to **three** entries, oldest first, each `{ words[6], age, pending[2] }`;
- **a serializer** per plane (`den_sr[i]`, 16 bits) and a **bits-left count per parity** (`left[P]`, 0..16);
- the held output latch `den_out` (unchanged) and nothing else (the history is retired, D7-A1: in the machine `den_hist[6]` is replaced in place by this state, 48 bytes; in the Reference it stays, unwritten).

**The identity with today's picture** holds when **(i) BPLCON1 is constant over the words involved, (ii) BPLCON0's HIRES bit is constant over them, (iii) BPL1DAT landings are at least four colour clocks apart, (iv) under C-DN12 a hires delay is at most 7.** Outside it the picture differs, and the cases below pin the difference: a **mid-line HIRES change** shows 6 + 2*d periods earlier (T-HSW-*); **two writers landing less than four colour clocks apart** are decided by the overflow rule (T-OVERFLOW), an invention.

**R1. A landing** (BPL1DAT: `bpl_tick`'s plane-1 landing, a CPU write or a Copper MOVE; the two call sites of `den_load_words`, unchanged) appends `{ the six words, age 0, pending = both }` before the clock's first period. If three entries are queued, the **oldest is discarded** first (its words never display): **an invented rule (no source, no photograph), reached only by two writers (a single writer cannot land more often than every four colour clocks: a Copper MOVE 4 colour clocks, a 68000 `MOVE.W Dn,(An)` 8 CPU clocks = 4 colour clocks, hires DMA 4 colour clocks), declared in C-DN11 with its trigger**. `den_pf_quiet` := 0, exactly where it is cleared today (inside `den_load_words`, ADR-0042 D2).

**R2. A period** (u, q = u mod 4, `hires` and the two delays as they stand in this clock: BPLCON1 and BPLCON0 are read per colour clock, C-DN1):

```
for P in 0, 1:
    d  = delay(P)                       ; if hires and C-DN12 (D2 (a)):  d := d & 7
    T  = 6 + 2*d                        ; the load's age (C-DN11)
    W  = 16 if hires else 32            ; periods per word (16 pixels)
    for each entry e, OLDEST FIRST, with e.pending[P]:        ; the loop does NOT stop at the first match
        if e.age >= T and (e.age - T) mod W == 0:
            den_sr[i] := e.words[i]  for the planes i of parity P
            left[P]   := 16 ;  e.pending[P] := 0
            for every entry o OLDER than e:  o.pending[P] := 0   ; THE RULE (C-DN11): a load for P drops every older entry still pending for P
if hires or q even:                     ; a pixel boundary (D3 step 1, Case A)
    for each plane i (parity P): out_i := (left[P] > 0) ? bit 15 of den_sr[i] : 0   ; a dry serializer emits 0 (C-DN5)
    for each parity with left[P] > 0: shift its planes left by 1 ; left[P] -= 1
else: den_out holds                     ; Case B: a lores pixel is two periods
b_i := out_i    for i < BPU (BPU = 7: none)  and  0 otherwise              ; the pixel appears in this period (no delay line)
for each entry: age += 1
remove every entry with pending = (0, 0), WHEREVER it stands in the queue, and every entry whose age is now > 68      ; stale: dropped at the end of the period in which its age was 68
```

**One rule of removal and of "lost", written identically in the ADR (D2-A1) and C-DN11.** *When an entry loads for a parity, every older entry still pending for that parity is dropped; the oldest-first loop does not stop at the first match; an entry with nothing pending is removed wherever it is; an entry is dropped at the end of the period in which its age is 68 (so an entry that loads at exactly 68 is shown).* **The drop-older rule (the first clause) is an invention** (no source, no photograph; the photographs do not speak against it), declared in C-DN11 with the overflow rule, the stale cut and the depth; it bites only where landings are not exactly one word apart while BPLCON1 changes. With it a dead entry is never behind a pending older one, so **removing from the head only (the scratch instrument's form) and removing anywhere (this text's form) give the same picture**, and T-SWEEP compares the two forms. **Why 68 (N2):** T_max + W = (6 + 2*15) + 32, the latest period at which a word that missed its load point once can load; **in lores** an entry that has not loaded by then has missed its load point and the whole word after it (in hires, W = 16 and T at most 20, an entry has up to four chances before 68: 20, 36, 52, 68; the cut is a bound on the age, not a count of misses); dropping it is an invention and bounds the age to one byte. A load at exactly 68 is reachable and shown (T-STALE-EDGE). (Draft 1's 128 had no derivation; the two texts disagreed by one.) **Why three entries (N3):** under C-DN12 a hires delay is at most 7 (load at most 20 periods after the landing), a lores delay at most 15 (36); with a missed word's extra word an entry lives at most 68 periods (lores), a single writer lands every 32 periods or more in lores, so three suffice for any single writer; two writers can overflow them (R1).

Steps 4-8 of D3 (window, colour selection, emit, sprites, collisions) are **unchanged** and read b_i as they read today's tap.

**R3. What follows, and what the tests pin** (every interval is the set of periods at which plane 1's bit is 1; "W" = a BPL1DAT landing, "C" = a BPLCON1 write, both at colour clock h, landing after that clock's tick and acting from clock h + 1, as in the existing latch-driven tests: `LOAD_HPOS` 40 gives a first pixel at period 170; BPU 1, window wide open):

| case | setup | plane 1 is set over (periods) | meaning |
|---|---|---|---|
| T-CONST d0 | lores, d = 0; W ffff @40 | [170,202) | = today (C-DN9, C-DN10) |
| T-CONST d5 | d = 5; same | [180,212) | = today |
| T-CONST d12 | d = 12; W ffff @40, W f0f0 @48 | [194,234), [242,250) | = today; a lores delay of 12 uses all four bits |
| T-CONST d15 | d = 15; W ffff @40, f0f0 @48, 0f0f @56, ffff @64 | [200,240), [248,256), [272,280), [288,328) | = today; the load (36) falls after the next landing (32): two words in flight |
| T-DASH | d = 0; W ffff @40; C = 15 @44 (a write after the word is loaded) | **[170,202)** | **no pixel shown twice.** Today's tap gives [170,180), [200,232): the word's last 15 pixels again, the dash |
| T-INC-BEFORE | d = 0; W @40; C = 5 @44; W @48; W @56 (ffff) | [170,202), [212,276) | an increase before the next landing: a gap of 10 periods (5 pixels) |
| T-INC-WINDOW | d = 0; W @40, W @48; C = 5 @49; W @56, W @64 | [170,202), [212,308) | the write lands between a word's landing (196) and its load (202): that word takes the new delay |
| T-INC-AFTER | same with C = 5 @51 | [170,234), [244,308) | the write lands after the load: the next word is delayed, the gap follows it |
| T-DEC-EARLY | d = 5; W ffff @40, f0f0 @48; C = 0 @49; W 0f0f @56, ffff @64 | [180,210), [218,226), [242,250), [258,298) | the decrease lands before the word's old load point and its new one (202) is still ahead: it loads there, overwriting the last pixels of the word before |
| T-DEC-MISS (low edge) | same words; C = 0 @50 | [180,212), [242,250), [258,298) | the new load point (202) has passed (the write acts from period 204): the word is **missed**; the next word's load (234) coincides with its own and wins: **the word is lost, and the picture is black from 212 to 234** (16 - 5 = 11 pixels) |
| T-DEC-MISS (high edge) | C = 0 @52 | identical to the line above | the missed region's upper edge |
| T-DEC-LATE | C = 0 @53 | [180,220), [228,234), [242,250), [258,298) | the word was loaded (212) before the write (216): nothing is black; the next word's load (234) cuts it after 11 pixels (its last 5 are dropped) |
| T-DEC-LAST | d = 5; W ffff @40, f0f0 @48; C = 0 @51; no more words | [180,212), [234,242), [250,258) | a missed word with **no next word** loads a whole word later (32 periods) |
| T-QUEUE-FOUR | d = 5; W ffff @40, f0f0 @48; C = 0 @51; W 0f0f @56, ffff @64, f0f0 @72, 0f0f @80 | [180,212), [242,250), [258,306), [314,322), [338,346), [354,362) | a miss followed by landings at the DMA cadence |
| T-OVERFLOW | d = 15; W ffff @40, f0f0 @41, 0f0f @42, aaaa @43 | [204,208), [212,214), [216,218), [220,222), [224,226), [228,230), [232,234), [236,238), [240,242) | four landings in four clocks, three fit: **the oldest (ffff) is discarded** and never displays |
| T-ODDEVEN | BPU 2, d = 0; W ffff:ffff @40; **C = $30 @44** (PF2H = 3, PF1H = 0); W ffff:ffff @48, @56 | plane 1 [170,266); **plane 2 [170,202), [208,272)** | only the even playfield is delayed: a gap of 6 periods in plane 2, none in plane 1 |
| T-HIRES-INC | hires, d = 0; W @40; C = 5 @42; W @44, @48, @52 | [170,186), [196,244) | the same in hires: the gap is 10 hires periods |
| T-HIRES-CONST d3 | hires, d = 3; W @40 | [176,192) | = today |
| T-HIRES-MASK d8 | hires, d = 8; W @40 | **[170,186) if C-DN12 (D2 (a)); [186,202) if today's four bits (D2 (b))** | bit 3 of a hires delay |
| T-MIDWORD | d = 0; W ffff @40; W aaaa @43 | [170,184), [186,188), [190,192), [194,196), [198,200), [202,204), [206,208), [210,212) | **C-DN7 as amended:** the first word runs until the second *loads* (period 182), not until it lands (176). **The picture is today's** (the old truncation at the landing and the new one at the load fall on the same output period); what differs is the serializer's state, which D7-A1 re-derives |
| T-NOLOAD | d = 0; W @40; C = 7 @44; no more words | [170,202) | a delay change with nothing pending changes nothing |
| **T-LOST** (B3) | d = 5; W ffff @40; C = 0 @43 (the word is missed); W f0f0 @44 | [186,194), [202,210) | **the rule:** the younger word loads at 186 and **drops the missed older one**, which never shows (draft 1's R2 text drew the older word after the younger, [202,234)) |
| **T-REMOVE** (B3) | d = 5; W ffff @40; C = 0 @43; W 0000 @44, @45, @46 | (nothing) | a dead younger entry behind a pending older one: the first zero word that loads drops the older word; the removal "anywhere" of the text and the removal "from the head" of the instrument now give the same picture |
| **T-STALE** (N2) | d = 15; W ffff @40; C = 1 @47; C = f @50; C = 1 @56 | (nothing) | the writer moves d between 15 and 1 so that no compare fires; at age 68 the entry has not loaded and is dropped (with a stale cut of 128 it would load at period 236, [236,268)) |
| **T-STALE-EDGE** (N13) | d = 15; W ffff @40; C = 1 @43; C = f @50 | [232,264) | the compare at age 36 misses (d = 1 then), d is 15 again at age 40, and the word loads at **exactly age 68** (period 232) and is shown; with a cut at 67 it would be dropped one period before (nothing), with 69 or 128 it is the same picture (loads fall at even ages only, so a cut at 69 is equivalent). Today's tap: [176,232) |
| **T-DROP-TWO** (N14) | d = 5; W ffff @40, f0f0 @41, 0f0f @42; C = 0 @43 | [186,194), [202,210) | three entries pending (landings one clock apart: two writers); the younger loads and **drops both older ones**. The variant "a load drops only the next-older entry" draws [186,194), [202,234) (the oldest word survives and loads later). Today's tap: [176,178), [186,194), [202,210) |
| **T-HSW-UP d0** (B2) | lores, d = 0; W aaaa @40; BPLCON0 HIRES set @44 | [170,172), [174,176), [178,180), [181,182), [183,184), [185,186), [187,188), [189,190) | the rate change acts from clock 45 (period 180) and **the model shows it there; today's code shows it 6 periods later** ([182,184), [186,187), [188,189), [190,191), [192,193)) |
| **T-HSW-UP d5** (B2) | the same, d = 5 | [180,181), [182,183), [184,185), [186,187), [188,189), [190,191), [192,193), [194,195) | the model changes rate at 180; today's code 16 periods (6 + 2*5) later: [180,182), [184,186), [188,190), [192,194), [196,197) ... |
| **T-HSW-DOWN d0** (B2) | hires, d = 0; W aaaa @40; BPLCON0 HIRES cleared @44 | [170,171), [172,173), [174,175), [176,177), [178,179), [180,182), [184,186), [188,190) | the model changes rate at 180; today's code keeps the hires rate six periods longer ([180,181), [182,183), [184,185)) |
| **T-ACROSS-HPOS0** (N7) | d = 15; W ffff @222; two lines read | line 1: none; line 2: [20,52) | a pending word crosses hpos 0 (a replay boundary): state in `am_denise_t`, not in the record; the picture is today's (a constant delay) |
| **T-RESET-MID** (N7) | W ffff @40; the RESET instruction's `am_denise_reset` at 44 | no pixel of that word on the line; the queue empty; `den_pf_quiet` = 1 once the serializers are dry | **specified, not measured in the instrument** (it needs the harness's reset path); Gate 3 writes it as a state test on both trees |

These numbers come from `docs/gate1_scratch/dlmodel.py` (the model of R1-R2 in Python) and were **reproduced by the C instrument on every case (31 with revision 3's two: `gate1_evidence/cases_rev2.txt`) and on 800 random cases** (`docs/gate1_scratch/fuzz2.py`, seed 551: **400 general** - hires and lores, delays 0-255 in BPLCON1, 2-8 events per line of landings, BPLCON1 writes and BPLCON0 HIRES switches, spacing 1-8 colour clocks, planes 1 and 2 - **and 400 with two writers**: 4-10 events, landings 1-3 colour clocks apart with writes between them, which reach the overflow rule and the rule of removal): **800 of 800 equal** (`docs/gate1_evidence/sweep_rev.txt`; the Python model removes dead entries anywhere, the C instrument from the head only, so the sweep compares the two forms). **The sweep is not blind to the rule:** the same 800 cases with draft 1's reading (M10) differ on 94 of them (17 general, 77 two-writer). They are what Gate 3's tests pin (section 2).

**R4. What is not changed:** the fetch (`bpl_tick`) and its landings; the Copper and every MOVE; the window; sprites; colour selection and BPU masking (b_i := 0 for i >= BPU, and for BPU = 7 none); C-DN9 (the unit); C-DN5 (a dry serializer emits 0); the record (ADR-0066: the inputs are the same landings and the same BPLCON1 writes in the same order); audio and timing (Denise only: measured, section 6).

## 2. The tests (new, in `releases/R0551_Scroll_Delayed_Load/tests/host/`; written first and run red against the unchanged tree, then green)

**One source, built twice** (`test_scroll_delayed_load.c`: against `aminds_machine` and against `aminds_reference`, as R0530, R0531 and R0549 did; registered in ctest and `verify`); the Reference's finished line is read through its own accessor behind one shim. **The harness is the existing latch-driven one** (`stage`, `drive_to_hpos`, `chip_write`, `finish_line`, `line_of`: `tests/machine/test_denise_playfield.c`), reused by `#include` of its helpers, never edited.

| case | what it asserts |
|---|---|
| **every row of the section 1 table (R3)** | plane 1 (and plane 2 for T-ODDEVEN) of the finished line equals the interval list **exactly**, on the machine and on the Reference |
| **T-SWEEP** | **two generators**, 400 seeded random cases each (seed 551; `docs/gate1_scratch/fuzz2.py`): **general** (hires and lores, 2-8 events per line of BPL1DAT landings, BPLCON1 writes and BPLCON0 HIRES switches, spacing 1-8 colour clocks) and **two writers** (4-10 events, landings 1-3 colour clocks apart with writes between them: the region that reaches the overflow rule and the rule of removal, B3). Compared with **the model embedded in the test as a C function** (R1-R2 in about 40 lines: the preserved-reference form of `test_denise_hoists`, ADR-0051's C-M2 rule: the computation is written from this specification and shared with no tree); machine = model = Reference, period by period. **The model removes dead entries anywhere (R2's text); the instrument removes from the head only: the sweep therefore also proves the two forms equal** |
| **T-EQUIV** | **under the identity's four conditions (section 1: constant BPLCON1, constant HIRES, landings four colour clocks or more apart, a hires delay of at most 7)**, for every constant delay 0-15 (lores) and 0-7 (hires; 0-15 only under D2 (b)) and every landing phase, the pixel placement equals `pixel_period(k, d, hires)` of `test_denise_playfield.c`: a constant delay still shows today's picture. **Outside the conditions the cases of R3 say what the picture is (T-HSW-*, T-OVERFLOW, T-HIRES-MASK d8)** |
| **T-QUIET** | after the last word has shifted out and every entry is loaded or dropped, `den_pf_quiet` becomes 1 and stays; **a pending entry keeps it 0** (M-QUIET); in the Reference `den_hist`'s bytes stay as reset (it is unwritten); in the machine the member no longer exists; **a pending entry across hpos 0 keeps the quiet run off** (T-ACROSS-HPOS0 as a state test) |
| **T-STALE-EDGE, T-DROP-TWO** | rows of the R3 table; **the stale boundary and the three-entry drop are pinned on the real code by these two, and by M12b and M14b** |
| **T-PIN-STATE** | the pending count never exceeds 3; `left[P]` never exceeds 16; **an entry's age never exceeds 69** (one byte) |

**`mutate_scroll_delayed_load.sh`** builds each variant from a scratch copy of `src/`, `include/` and `reference/` (R0549's `mutate_idle_claim.sh` pattern: the same edit in both trees by pattern, exit 3 if the pattern is absent, each mutant must die in both trees, M0 must pass in both). **The kills below were measured on the scratch instrument** (`docs/gate1_scratch/mutrun2.py`, 31 cases, `docs/gate1_evidence/mutants_rev2.txt`; revision 2's table is `mutants_rev.txt`); Gate 3 re-measures them on the real code:

| mutant | edit | killed by (measured) |
|---|---|---|
| M0 | none (the control) | nothing may fail |
| M1 | load offset 4 instead of 6, the output delayed by 2 so that constant delays keep today's pixel positions | T-DEC-MISS (high edge, C = 0 @52), T-HSW-UP d0, T-HSW-UP d5, T-HSW-DOWN d0, T-STALE, T-STALE-EDGE |
| M1b | load offset 0 (the load at the landing), the output delayed by 6 | T-INC-WINDOW, T-DEC-EARLY, T-DEC-MISS (high edge), T-DEC-LAST, T-QUEUE-FOUR, T-LOST, T-REMOVE, T-HSW-UP d0, T-HSW-UP d5, T-HSW-DOWN d0, T-STALE, T-STALE-EDGE, T-DROP-TWO, T-ACROSS-HPOS0 inc |
| M2 | a pending word loads as soon as its age has reached the target (a level compare: no waiting a whole word) | T-DEC-MISS (both edges), T-DEC-LAST, T-QUEUE-FOUR, T-LOST, T-REMOVE, T-STALE, T-STALE-EDGE, T-DROP-TWO |
| M3 | one pending word instead of three | T-CONST d15, T-HIRES-INC, T-OVERFLOW |
| M4 | the even planes read PF1H | T-ODDEVEN |
| M5 | hires bit 3 not masked (**only meaningful with D2 (a)**; with D2 (b) the mutant masks it) | T-HIRES-MASK d8 |
| M6 | a missed word is dropped at once instead of waiting | T-DEC-LAST, T-STALE-EDGE |
| M8 | the fourth landing is dropped instead of the oldest | T-OVERFLOW |
| M9 | a lores delay masked to three bits | T-CONST d12, T-CONST d15, **T-OVERFLOW** (draft 1's table omitted it), T-STALE, T-STALE-EDGE, T-ACROSS-HPOS0 (and its variant) |
| M10 | the old tap restored (the unchanged tree itself) | **measured on the current code** (`docs/gate1_evidence/cases_rev.txt`, "base == model"; revision 3's two cases in `cases_rev2.txt`): **22 of the 31 cases differ** - T-STALE-EDGE, T-DROP-TWO, T-DASH, T-INC-BEFORE, T-INC-WINDOW, T-INC-AFTER, T-DEC-MISS (both edges), T-DEC-LATE, T-DEC-LAST, T-ODDEVEN, T-HIRES-INC, T-HIRES-MASK, T-NOLOAD, T-OVERFLOW, T-QUEUE-FOUR, T-LOST, T-REMOVE, T-HSW-UP d0, d5, T-HSW-DOWN d0, T-STALE; the nine equal (unchanged by revision 3): T-CONST x 4, T-DEC-EARLY, T-HIRES-CONST d3, T-MIDWORD, T-ACROSS-HPOS0 (and its variant) |
| **M11** (B2) | the shift rate follows BPLCON0's HIRES bit six periods late (today's behaviour for a mid-line switch) | **T-HSW-UP d0, T-HSW-UP d5, T-HSW-DOWN d0** |
| **M12** (N2) | the stale cut at 128 instead of 68 | **T-STALE** |
| **M13** (B3) | an older pending entry of a parity survives a younger load for that parity (draft 1's reading of the prose; R2's text of draft 1) | **T-LOST**, T-DROP-TWO (and the sweep: 94 of 800 random cases differ, 77 of them two-writer) |
| **M12b** (N13) | the stale cut at 67: an entry may not load at age 68 | **T-STALE-EDGE** (the 29 earlier cases and the 800 sweep cases did not kill it) |
| **M14** (N14) | a load drops the older entries of **both** parities | **T-OVERFLOW** (and the sweeps: 40 of 400 and 139 of 400, the blind review's runs) |
| **M14b** (N14) | a load drops **only the next-older** entry | **T-DROP-TWO** (and the sweeps: 1 of 400 and 24 of 400, the blind review's runs; no earlier case killed it) |
| **M-QUIET** (N7) | the quiescence predicate without "no word pending" | **T-QUIET** (a state test: Gate 3 measures it on the real code; the instrument cannot) |
| **M-RESET** (N7) | `am_denise_reset` leaves the queue | **T-RESET-MID** (Gate 3, a state test) |
| **M-HIST** (B4) | the machine's new state written into a cell R, cell A or ring word instead of the private image | **T-LAYOUT** of ADR-0080 D3.3 (the existing check, which Gate 3 runs) and the four `sizeof` asserts; not measured in the instrument |

M10 is the old tap itself, and the old code was run on the cases (numbers from draft 1's case set, kept): T-DASH [170,180), [200,232) (no longer [170,202)); T-INC-BEFORE [170,276) (no gap); T-DEC-MISS (C = 0 @50) [180,210), [218,226), [242,250), [258,298) (no gap); T-DEC-LATE (C = 0 @53) [180,216), [218,226), [242,250), [258,298); T-HIRES-MASK d8 [186,202); T-ODDEVEN plane 2 [170,272) (no gap). A mutant that no case kills is a gap in the cases, not in the mutant.

### Re-derived where they live (Manifest 6.5; each annotated "R0551 / ADR-0037 A1")

These are the assertions that fail on the scratch instrument (ctest on a full build of the scratch tree with the final model; the list is in `docs/gate1_evidence/ctest_scratch.txt`; ctest was run to test 198 of 293 and the Denise suites directly). The rule: **what a test asserts about the picture is re-derived from this specification; what it asserts about internal state is re-derived from D7-A1's state, never loosened.**

- **`tests/machine/test_denise_playfield.c`** (4 checks): **group 6's mid-line BPLCON1 assertion** (about line 1554, the C-DN1 pixel clause: "inverts at 4w") is rewritten from R3: the picture is stable at 4w and changes at the next load (T-INC-WINDOW / T-INC-AFTER give the numbers); the three **state** assertions (lines 2341, 2347, 2352: a BPL1DAT write "sets sixteen bits remaining", a colour clock spends two, a second write mid-word "replaces the serializers at once") are re-derived from D7-A1's state (C-DN7 annotated). The latch-driven constant-delay probes (`pixel_period`) pass unchanged.
- **`releases/R0445_Denise_Pipeline_Hoists/tests/host/test_denise_hoists.c`** (Q4 (a)): its preserved reference `den_shift_reference` (the old tap, in both trees under `AM_DENISE_HOISTS_SELFTEST`) is replaced by the specification's own C model (R1-R2), so the hoisted `den_shift_cck` is compared with a computation written from A1, not from itself.
- **`releases/R0484_Denise_Serializer_Step/tests/host/test_denise_serializer_step.c`** (3 failures): the same comparison, re-derived.
- **`tests/machine/test_denise_quiescence.c`** (21 failures): the ten `tests/machine/frozen/denise_state_*.golden` files (bpuraise, clxsweep, dmawake, pfdual, pfham, pfprobe, pfscroll, rundry, sprmerge, sprpri) and their LIVENESS checks. **Their published lines must not move** (the proof Gate 3 owes: the lines of every record equal the old goldens'; only state fields differ); the state fields and the predicate are re-derived from D7-A1.
- **`tests/machine/test_denise_trace.c`** (2: `busy`, `busyreal`, record 64): re-derived the same way; the 42,009-record `rulez` golden passes unchanged.
- **The structure scripts** `tests/check_denise_structure.sh` (writers of `den_sr`, `den_sr_left`) and `tests/check_denise_process_structure.sh` (16; and R0541's (5)(9) field-count check, which counts the base's 53 `am_denise_t` fields by name and will count the new ones): the writer sets and the count are re-derived, each annotated.
- **The pin scripts** of section 6 (B12, RB4/RB5, CS7 and their mutant baselines).
- `test_bitplane_dma` passes unchanged.

## 3. Code sites (main `da528858`; both trees change identically in meaning, differently in form)

**Machine** (`src/machine/am_denise.c`; `include/aminds/am_denise.h`, whose two `am_denise_t` variants, `AM_CORES` and not, carry the Denise-own fields at lines 100-200):
- `den_load_words` (line 24-51): R1. The body that fills `den_sr` and sets `den_sr_left` is replaced by the append; `den_pf_quiet = 0` stays.
- `den_shift_cck` (1096-1240): R2. **Its R0445 form (four periods at once, `k_spread` / `k_lores_push` / `k_hires_mask`) is Gate 3's to keep or replace;** the requirement is the cost bound of A1.6 (a path for a constant delay with nothing pending that costs what today's does).
- the tail of `den_tick` (the quiescence predicate, line 1680-1686): gains "no word pending" (D7-A1).
- `am_denise_reset` (2025-2026): clears the queue and the counts.
- **`den_sr_left`** (`am_denise.h:122/:179`, written at `am_denise.c:50` and `:1230`, read at `:1681`): **its fate is a Gate 3 choice, not made here** - stays and is written as the larger of `left[0]` and `left[1]`; retired in place (the count 52, the four `sizeof` figures re-computed, any change a question to Francesco); or stays as dead state with a register row - with the options and what each touches in `docs/adr_0037_a1.md` D7-A1. The Reference's twin likewise.
- `den_shift_reference` (1251-1380, `AM_DENISE_HOISTS_SELFTEST`): **re-derived**, below.
- `den_hist` (the field at `am_denise.h:110` and `:166`, `uint64_t[6]`, 48 bytes at offset 152 in both layouts): **replaced in place by the pending-load state** (D7-A1, the layout decision (a), with the compiler's figures: `docs/gate1_evidence/layout_figures.txt`). **OFF `sizeof(am_denise_t)` 15,744 and `sizeof(am_machine_t)` 1,486,032, ON 1,892,992 and 5,060,736: none moves, no offset moves; the HAL's `_Static_assert`s, `mmu.h`, `tests/machine/test_disk_drive.c:1416/1434`, CD4 and the image recipe's declared-file list are untouched.** **ON placement: the private image before cell D (core 1's region, 116 bytes of slack before cell D at 8,192), never cell R, cell A or the ring** (ADR-0080 D3.3 (2); T-LAYOUT).

**Reference** (`reference/src/machine/am_chipset.c` and `reference/include/aminds/am_chipset.h`, by one patch): `den_load_words` (7678), `den_shift_cck` (8804), the preserved reference (8947-9096), the call (9251), the predicate (9388), the reset (941-944); the struct fields at `am_chipset.h` 2584-2720 (`den_sr_left`, `den_out`, `den_pf_quiet`) and 2755 (`den_hist`). **`den_hist` stays, unwritten (`R-DNHIST-REF`), and the new fields are declared AFTER it** (the header's own rule: tests assert `offsetof(am_chipset_t, den_hist)` as the end of a pinned prefix; a field declared before it breaks them for a reason no reader would connect to them).

**The patch.** `reference/corrections/R0551_scroll_delayed_load.patch`, **one new file**, a unified diff against the named commit `8aa205e5` (paths `a/src/machine/am_chipset.c`, `a/include/aminds/am_chipset.h`), cut with the base's context and the hunk line numbers of the sequential application (as R0549's: README step 1 read as "the base's context; hunk line numbers as for the sequential application"). It applies **strictly after R0530, R0531 and R0549** (file-name order: `R0530_level_latch`, `R0531_last_sector`, `R0549_blitter_idle`, `R0551_scroll_delayed_load`): `git apply --check` then `git apply`, no fuzz, to a clean extract of `8aa205e5` plus the three before it. **Expected to apply:** R0530 touches `am_chipset.c` at the CIA level latch and the header's matching fields, R0549 `blt_tick`; the Denise lines are elsewhere (Gate 3 confirms by running it). Then `reference/src/machine/am_chipset.c` and `reference/include/aminds/am_chipset.h` are made equal to the result, `reference/MANIFEST.sha256` regenerated (every file and one line per patch), the README's correction table gets the row (patch, sha256, release R0551 / ADR-0037 A1, tag `frozen-reference-r0551`), and `tests/check_reference_frozen.sh` / `reference_recipe_check` (RB4, RB5) is shown able to fail over **four** patches by `releases/R0551_Scroll_Delayed_Load/tests/host/check_reference_correction_r0551.sh` (R0549's harness extended to the fourth patch: a tampered byte, a deleted/edited/extra patch, a README row changed/removed/stale, a fifth patch without a row, strict application refused on one altered context line).

**The tag** `frozen-reference-r0551` is created at the freeze; `frozen-reference`, `-r0530`, `-r0531` and `-r0549` stay.

## 4. The re-derivations (what the Reference's correction changes in `golden/`)

Measured on the final model, every field of each title, machine and Reference both (`docs/gate1_evidence/titles_final.txt`):

| title | fields | F lines that change | END (before / after) |
|---|---|---|---|
| State of the Art | 12,800 | **0** | `a24f1cbf52f4a301` / unchanged |
| Capricorn One | 12,000 | **804**, all in fields 3,673-4,689 (16 stretches, one dash line per field), **only the frame-hash column** (audio hash, samples, lines, last column equal on all 12,000) | `15b04598f6018151` / **`26f31b66fe4dd40a`** |
| Workbench 1.3 | 6,000 | **0** | `e1ce9bfd845c532c` / unchanged |

- **`golden/capricorn_one/manifest.txt`:** the 804 F lines and the END line change; every other line stays. **`stages.txt` is unchanged** (the eight anchors, fields 200-11,825, all lie outside 3,673-4,689; their frame hashes were checked to equal the committed S lines, as were all 20 stage fields of the three titles). **`golden/state_of_the_art/` and `golden/workbench_13/` do not change at all.**
- The final model's frame hashes equal the Gate 0 prototype's on all 12,000 fields of *Capricorn One*: the 804 changes are exactly the dash lines (16,416 pixels, one line per field, columns 776-799, all black after).
- **Reference == machine:** 12,800, 12,000 and 6,000 of the same. The Oracle at epsilon = 0 is read by Gate 4 on the real code.
- `golden/capricorn_one/profile_host.txt` is regenerated with the manifests and not compared.
- Hires bit 3 masked or not: the F lines of all three titles are identical either way.

## 5. The R0549/R0531 guards and what must not move

`check_reference_correction_r0531.sh` and `..._r0549.sh` keep passing (they count two and three corrections: **their counts are re-derived to include the fourth patch, where they live, each annotated "R0551"**: the guard prints "plus N correction(s)"). The blast-radius sweep (Family A corollary b): grep the repository for `09558f1d`, the B12 hash, the three old END totals (`a24f1cbf52f4a301` stays; `15b04598f6018151` moves), `frozen-reference-r0549`, and the previous values of every pin below, and give each hit a disposition, as R0549's `gate4_host.md` did.

## 6. The pins that hold the machine tree, re-cut (each previous value recorded where it moves)

On the scratch tree (which edits `src/machine/am_denise.c` and `reference/src/machine/am_chipset.c` only, and is therefore a bound, not a prediction) the following already fail, **exactly the pin families R0549's plan named plus the Denise-state ones** (`docs/gate1_evidence/ctest_scratch.txt` has the full list):

- `tests/check_smp_barrier.sh` **B12** (the untouched-set hash; `tests/check_smp_barrier.sh:1007` lists `src/machine/am_denise.c` among R0541's exceptions: its pin is re-cut) and `smp_barrier_unit`;
- `tests/check_reference_frozen.sh` / `reference_recipe_check` (**RB4/RB5**);
- **CS7**: `cores_structure_check` and `cores_off_preprocessed_identity` (the OFF-preprocessing identity of `am_denise.c`/`am_chipset.c`; previous value `09558f1d`);
- the baselines of `r0543_default_flip_mutants` and `cores_mutants` that read them;
- **R0541's field-count check lives in `tests/check_denise_process_structure.sh`** ((5)(9), lines 155-204 for the OFF layout, its ON block at about 330-395): it counts the base's 53 `am_denise_t` fields by name and demands a reset line in `am_denise_reset` for each: **`den_hist` leaves the list, the new member joins it with its reset line** (the count stays 53 for one member **if `den_sr_left` stays a field**; 52 if it is retired: D7-A1's `den_sr_left` item, Gate 3's choice), and the parser must read the new declaration (R0532's rule: a member silently dropped from the list is a failure); **`tests/check_denise_structure.sh`** (the writer counts of `den_sr`, `den_sr_left`, `den_out`, `den_hist` at its lines 432 and 804-845) likewise;
- the Denise structural scripts (the writer counts of `den_sr`, `den_sr_left`, `den_out`, `den_hist`; the new fields' writers: `den_load_words` for the queue, the Denise step for the rest);
- R0445's `test_denise_hoists`, R0484's `test_denise_serializer_step`, R0433's state goldens (`tests/machine/frozen/denise_state_*.golden`) and `test_denise_trace`'s two records: **internal state, re-derived from D7-A1's state**; the pixel-level goldens do not move.

## 7. Measurements (commands; scratch only, `/home/francesco/aminds-build/r0551-gate1/` and `.../r0551-gate1rev/`)

- Titles: `titles.sh <tag> <builddir> <exe>` runs the three titles; `cmp2.py <tag>` compares with `golden/` (F lines): 12,800 / 12,000 / 6,000 fields. The scratch instrument is `dl.inc` included by both trees' Denise file (`docs/gate1_scratch/`).
- Photographs: `run2.sh` / `run3.sh` (a test disk to field 1,250, frames at 1,250; today's code and the model), `jpgy.py` (decoder), `runs.py`, `score.py` (the five timing photographs), `osc.py`, `counts.py` (overscan), `hilo_read.py`, `hilo_feat.py`, `simple_read.py`, `simple_cmp.py` (the thirty further ones); model against machine: `mutrun2.py` (cases and mutants), `fuzz2.py` (the two 400-case sweeps), `lay.c` (the compiler's figures); the numbers are in `docs/gate1_evidence/*_rev.txt` and `layout_figures.txt`.
- **Not measured at Gate 1 (Gate 4's):** `verify` on a clean clone; the Oracle at epsilon = 0 on the real code; **core 1's per-replay busy cycles on the host, before and after, on *Capricorn One*'s heaviest phase, against A1.6's estimate** (R-GNG-TRIPWIRE is closed, a board reading in a K image: it is not read again on the host), and R0544's speedup (the scratch instrument is deliberately unoptimised: a per-period loop); the structural checks and the mutants' kills on the real code.

## 8. The board: images, the reading rule (declared before any capture), the run sheet

**The sitting is Francesco's alone; the session writes the run sheet and stops** (CLAUDE.md, the one named exception). Nothing here simulates it.

**The image recipe** (`tests/target/build_r0551_images.sh <commit> <out-dir>`, R0549's `build_r0549_images.sh` with the names changed; Gate 3 writes it): a clean clone at the commit outside every work tree, fresh named build directories, the ROM read in place; names of 13 characters **`r0551-bench-f`** (the shipped image: flip core and cut ON by the computed default, cores ON; one per title) and **`r0551-bench-h`** (R0544's hash-image options, `-DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON`, VSYNC OFF: *Capricorn One* and *Workbench 1.3*) and a host `cmp` build (`refexport_new` and `oracle` of the same commit) for `tools/board_compare_exit.sh`. Checks: the configure witness, the banner, `tools/check_rpi4_boot_image.sh` on every image, and **the machine diff against R0549's freeze: only R0551's declared files** (`src/machine/am_denise.c`, `include/aminds/am_denise.h`, the two Reference paths, `reference/MANIFEST.sha256`, `reference/README.md`, the patch). Sizes and sha256 go to `r0551_images.txt`; the kernels go to `/home/francesco/aminds-target-images/` with `SHA256SUMS` (the delivery directory keeps the current sitting only).

**Baselines that move with the new machine:** the H images' board Oracle compares with the corrected Reference (R0544's tool); the `bench_images` tables; R0544's speedup baselines; R0546's flip baselines read on the shipped image. Gate 4 re-reads them on the host; the board reading is the sitting's.

### 8.1 The five boots (his Q6 (a)) - "Parte R"

| # | image | title | stop | note |
|---|---|---|---|---|
| **R1** | F | *State of the Art* | `t=260` | as usual (no pixel of it changes on the host) |
| **R2** | F | *Capricorn One* | `t=250` | **the dash right of the ribbon, about 73-94 s: gone** (fields 3,673-4,689) |
| **R3** | F | *Workbench 1.3* | `t=200` | as usual; no write test (his Q8 (a)) |
| **R4** | H | *Capricorn One* | **`t=205` (about 10,000 `[BH]` lines; R0549's sitting read 12,165 lines at `t=240`)** | the board Oracle; **the compared range must include fields 3,673-4,689 (the capture must hold at least 4,700 `[BH]` lines: the old stop of 3,100 ended below the first corrected field and would have compared nothing that changed, N6)** |
| **R5** | H | *Workbench 1.3* | 3,100 `[BH]` lines or `t=205` | the board Oracle |

### 8.2 The reading rule, declared BEFORE any capture

Valid captures: complete to the stop (or longer), banner `r0551-bench-f` with `flip-core=on flip-cut=on` (F) or `r0551-bench-h` with `board-hash=on id=<commit>` (H), no `cores:` research block, `disk=` as listed; an invalid boot (an `ejected` disk, a wrong disk, a power cut) is repeated **once**; a second invalid capture is a STOP. **The first row that applies decides:**

1. **Hard stop (STOP, send the capture, do not repeat):** any `FATAL`/`WARNING` line; `throttled` other than `0x00000000` on any status line of R1-R3; ` flip: refused` or ` flip: torn`; on R1-R3 the last status line's `fmis`, `fskip`, `late`, `early`, `mix`, `fancbad`, `fstall` not all 0; `ratio` below 100 on any status line after `t=30` of R1-R3.
2. **No statement** (`statement.txt` absent or a key missing): not a pass. Silence is not consent.
3. **The board Oracle** (R4, R5: **R4's compared range must include fields 3,673-4,689, else the capture is NOT READ and is not a pass**; `tools/board_compare_exit.sh` with the images' own `refexport_new` and `oracle`, and `tests/check_cores_log_grammar.sh`): any field not equal, or an `EXIT` other than 0 -> **FAIL** (the board does not run the machine the Oracle holds equal to the corrected Reference; returned to Francesco). One field not compared (the line cut by the power-off) is read as at R0549.
4. **The dash** (`capricorn_dash`): `there` -> **FAIL** (the host shows it gone; the board shows it: the difference is the finding; returned). `changed` (he sees something else different near the ribbon) -> **PARTIAL** (reported, never accepted by the session).
5. **Tearing** not `gone` on any of R1-R3 -> STOP (R0546's closed result is the bar: "sparito").
6. **Picture or sound not as usual** on any of the three, stutter or flashing, lag, `firmware_same: no` -> STOP / not read.
7. **PASS:** rows 1-6 do not apply and the keys read `capricorn_dash: gone`, `capricorn_otherwise_as_usual: yes`, `sota_as_usual: yes`, `wb13_as_usual: yes`, tearing `gone` on all three, `picture_sound_usual: yes`, `stutter_or_flashing_seen: no`, `lag_noticed: no`, `firmware_same: yes`, and both H boots PASS row 3. **PASS closes R-CAPRI-LINE on the board.** A `lag_noticed: yes` beside it is read as PASS, reopened (R0550's wording) and waits for his word.

PARTIAL and FAIL are reported to Francesco and never accepted by the session. The reading script is `tests/target/scroll_sitting_reading.py` (Gate 3; with a second reader and `--selftest`, as R0544/R0546/R0550 did: mutants a threshold moved, row order swapped, a key ignored). **It reads words, not prose:** if his words fit no key the session asks which key he means and never maps them.

### 8.3 `statement.txt` (fixed keys; the session copies his words in `note` verbatim, in Italian)

`capricorn_dash: gone|there|changed`, `capricorn_otherwise_as_usual: yes|no`, `sota_as_usual: yes|no`, `wb13_as_usual: yes|no`, `sota_tearing`, `capricorn_tearing`, `wb13_tearing` (each `gone|less|as-before|worse`; the worst decides, in that order), `picture_sound_usual: yes|no`, `stutter_or_flashing_seen: yes|no`, `lag_noticed: yes|no`, `firmware_same: yes|no`, `note: <free text>`.

### 8.4 How this merges with R0550's sheet (his R0551 Q7 (a): one visit, two image sets)

R0550's draft (`releases/R0550_Presented_Area/specs/presented_area.md` 9.1) is a self-contained "Parte P" (boots P1-P5, image `r0550-bench-p`) and states the merge rules. **This block is the matching "Parte R"** (boots R1-R5, images `r0551-bench-f` and `-h`). **The joint sheet is the concatenation:** the preamble (kernels, firmware, `config.txt`, capture) once; then **set 1, "Parte R"** (the Denise correction alone, on today's presented area); then **set 2, "Parte P" on the integrated image** (R0551 and R0550 built from one commit on a common branch, after both have passed Gate 3). Rules that keep the merge mechanical: (i) **no boot number is shared** (R1-R5, P1-P5); (ii) each part names its own images, sha256 and capture names; (iii) P's reading reads status-line counters and his answers about the picture, which do not depend on the machine's behaviour, so **P1-P3 run on the integrated image** and the joint sheet says once "l'immagine P è quella integrata"; (iv) P5 always uses R0549's shipped image as the control; (v) **P2 (*Capricorn One*, stop `t=250`) also covers the dash (73-94 s): the joint statement carries `capricorn_dash_p2: gone|there` for the integrated image**, so the Denise correction is read twice and the integration is checked for neutrality. **What the joint visit gives up:** on P4's keyboard comparison the integrated image differs from the control by both changes (R0550's row 6 says what is then reported); R0551's own part has no keyboard boot.

### 8.5 Bozza della Parte R (the final sheet is `tests/target/run_sheet.md`, written at Gate 3 after ratification)

```
# Parte R: la lineetta di Capricorn One (R0551), circa 30 minuti

Che cos'è. È la prova sulla scheda della correzione che hai deciso il 1 novembre
("ordine: a con aggiunta della rimozione della linea su caprocorn on") e
approvato il 2 novembre ("R0551: Q1 a; Q2 a; Q3 a; Q4 a; Q5 a; Q6 a; Q7 a;
Q8 a"). Denise ora carica ogni parola dei dati un po' dopo il suo arrivo, in
base al valore di BPLCON1 in quel momento, invece di rileggere punti già
mostrati: è quello che fanno le foto dell'A500 vero. Sul PC la lineetta non
c'è più, e nei tre titoli non cambia nient'altro (su Capricorn One cambia una
sola riga per quadro, tra i quadri 3.673 e 4.689; su State of the Art e su
Workbench 1.3 non cambia un punto).

La seduta è tua e solo tua. Io non la faccio e non la simulo. Se qualcosa si
ferma come descritto sotto, non ripetere l'avvio: mandami la cattura così com'è.

Firmware e scheda: come al 1 novembre (start4.elf del 6 ottobre, lo stesso
config.txt, nessun armstub*.bin). I dischi in /aminds/disks/ sono copie.

I kernel (da copiare come kernel8.img; controllali con sha256sum -c SHA256SUMS
in /home/francesco/aminds-target-images/). Il banner (prima riga della cattura)
dice quale è: r0551-bench-f (quella che si spedisce) o r0551-bench-h (Oracolo).
 R1 kernel8-r0551-r1-f-sota.img       State of the Art     fermati a t=260
 R2 kernel8-r0551-r2-f-capricorn.img  Capricorn One        fermati a t=250
 R3 kernel8-r0551-r3-f-wb13.img       Workbench 1.3        fermati a t=200
    (qui scrivi le tue risposte, sotto, prima di andare avanti)
 R4 kernel8-r0551-r4-h-capricorn.img  Capricorn One (H)    t=205 (almeno 4.700 righe [BH])
 R5 kernel8-r0551-r5-h-wb13.img       Workbench 1.3 (H)    3.100 righe [BH] o t=205

Che cosa guardare
 R2 Capricorn One: tra circa 73 e 94 secondi, a destra del nastro che ruota, la
    lineetta (che sale di una riga a ogni quadro) NON c'è più. Il resto della
    scena come sempre. Più avanti, la schermata arancione tagliata a sinistra
    è un altro difetto (R-CAPRI-LEFTCOL, della Parte P): qui non cambia.
 R1 e R3: devono sembrarti quelli di sempre (sulla macchina non cambiano di un
    punto). Il test di scrittura non c'è, come hai deciso (Q8 a).
 Tutti: tearing (era sparito), scatti o lampi, immagine in ritardo.
 R4 e R5 (H): non devi guardare niente. Servono a confrontare la scheda con il PC,
    riga per riga. R4 (Capricorn One) lascialo andare fino a t=205, quando ha almeno
    4.700 righe [BH]: con meno, il confronto non arriva ai quadri corretti e non vale.
    R5 (Workbench 1.3) lascialo andare fino a 3.100 righe [BH] oppure a t=205.

Che cosa ferma la seduta (non ripetere, mandami la cattura): un blocco o una riga
FATAL o WARNING; "throttled" diverso da 0x00000000; "flip: refused"; un'immagine
o un suono molto diversi dal solito, in modo nuovo.

Le tue risposte (dopo R3), con parole tue; io leggo questi punti:
 - Capricorn One: la lineetta a destra del nastro (circa 73-94 s): non c'è più /
   c'è ancora / è cambiato qualcos'altro.
 - Capricorn One, per il resto: come al solito: sì / no.
 - State of the Art e Workbench 1.3: come al solito: sì / no.
 - Il tearing, su ciascuno dei tre: sparito / meno / come prima / peggio.
 - Immagine e suono come al solito: sì / no. Scatti o lampi: sì / no.
   Immagine in ritardo: sì / no. Firmware ancora quello del 6 ottobre: sì / no.
```

## 9. Gate 4 and what is unsettled

**Gate 4 (host):** `verify` green on a clean clone (the timing tests alone, with nothing else running); the Oracle at epsilon = 0 on the three titles (R0541's `oracle_cores.sh`: frames and audio); `check_reference_frozen.sh` with four patches; the R0546 checks; **core 1's per-replay cost measured on the host before and after (A1.6's estimate: about 30,000 cycles of margin) and R0544's speedup read on the host with the final code**; the blast-radius sweep; the mutants. The board sitting is his.

**Unsettled (for the blind Gate 2, attempt 2, and for Francesco):**
- **D1 of the ratification sheet (re-put, third draft):** the load offset (6, which the photographs favour over 0 - the OCS `hilo` top group, gaps 10 and 6 against the photograph's 9.4 and 5.8 and against today's 7 and 3, and the overscan increase series, 12 / 8 / 4 / 0 against 13 / 9 / 5 / 1 and today's 9 / 5 / 1 / 0 at offset 0 - with the state goldens re-derived and every mid-line resolution switch drawn up to 6 periods earlier than today; or 0, the smaller change in the goldens that keeps today's picture of a switch). **Not claimed: that more offset is better** (hilo's scores are not monotone; the "+2 periods" knob is rejected by hilo), **or that hilo shows 6 to be right** (its bottom group is off by up to 3.9 in the model and 9.8 in today's code, and shows a gap of 10.8 hires pixels that no offset draws). **(b)'s state is the queue plus a 6-period delay line and its layout was not computed** (A1.4).
- **D2:** hires bit 3 (C-DN12); now 8 of 8 `simple` photographs.
- **D3:** the Denise datasheet's standing.
- **The performance bound** (A1.6) is an estimate and a Gate 4 measurement, not a measurement.
- **The residuals** (`gate1_photographs.md` section 5; `gate1_photographs_extended.md` section 5): the half-colour-clock line alternation, the hires left-gap start, odd/even untested, **when a BPLCON1 write acts against the load compare (the overscan increase series fit about two periods, half a colour clock, earlier; a reading consistent with three measurements, not a mechanism; registered under C-DN11 and C-DN1, not C-DN10: hilo rejects a global offset above 6)**, hilo's bottom-group gap (10.8 hires pixels, drawn by no offset), **`bpl0dat`'s second parallelogram (new research row `R-BPL0DAT-2ND`: the machine draws one of the two parallelograms, in base and model alike)**: all stay open and are registered with C-DN11's trigger or as research rows.
- **`den_hist`** (B4, decided): replaced in place in the machine; unwritten in the Reference (`R-DNHIST-REF`).
