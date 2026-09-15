> Reproduced verbatim as received from the `gate-architecture-review` subagent (Opus 5)
> on 2026-09-15, reviewing ADR-0031 Amendment A1 revision 5 at `fc39d53f`. Every finding and citation is kept.

# R0464 Gate 2 Architecture Review, attempt 5 (blind): ADR-0031 Amendment A1, revision 5

## Verdict: PASS WITH CONDITIONS (a recommendation for Francesco)

- **No blocking finding.** Every citation that is new or changed in revision 5 carries its claim. The false WinUAE dissent survives only as history, under correction notes.
- **The rules hold.** My own event model confirms them in every scenario I could build: 0 lost, duplicated or reordered words, 0 underruns, and DSKBLK always after the last store.
- **Four conditions, all text or test plan; no rule changes:**
  - A1 claims a re-armed write is continuous for the drive. In most phases it is not (C-1).
  - The clock's start and run sentences, and the order of steps inside the tick, still allow readings with different timing (C-2).
  - The re-arm tests, which may never leave `verify`, have no cost estimate. Read literally they are several times the 60 s budget (C-3).
  - The write cases at 100 and 120 CCK are ill-defined, and A1.3 overstates what the revision 4 sweep checked (C-4).
- The conditions can be applied before ratification. C-1 must also go into ADR-0061's parallel review.

## Model, effort, pins

- **Model:** this review ran on Opus 5 (`claude-opus-5`), as the environment reports.
  - The repository's `.claude/settings.json` holds only `permissions`: no model and no `effortLevel`.
  - `~/.claude/settings.json` sets `"model": "claude-fable-5-1[1m]"` and no `effortLevel`.
  - **Effort is not configured and is recorded as unknown.** The Machine Timing override is closed and does not apply.
- **Pins:** I re-hashed all six emulator copies and each matches the evidence file: WinUAE `disk.cpp` `9fa67318…` and `custom.cpp` `9385a46b…`; vAmiga `DiskController.cpp` `a7007ec2…`, `DiskControllerRegs.cpp` `e2d869e8…`, `DiskControllerEvents.cpp` `ab99e9a0…` and `Memory.cpp` `46ca9ca8…` (94,236 bytes, not the empty copy).
- **Sweep files:** both sweep sources match the hashes recorded in their result files.

## Claimed repair vs actual text

| id | claimed | actual at `fc39d53f` |
|---|---|---|
| **B-1** | Corrected across the blast radius | **Verified.** A1.3 `0031:708-716` matches `disk.cpp:4657-4663`, `:4665-4671` (comment quote exact), `:107`, `:3936`, `:3941-3949` and `:3962-4005`. Also corrected: H-F5 `:796`, A1.6 `:904-906`, A1.7 `:937`, A1.8 item 2 `:976-977`, evidence `:109-131`, state file `:52`. The old wording remains only in the dispositions (R0464 attempt 3 `:19-23`, R0462 attempt 2 `:11`), each followed by a correction note. The copies under `.claude/worktrees/` are excluded by `.git/info/exclude:11`. |
| C-1 | Keep phase; run only while a write is active or a word is presented | **Rule applied** (`:578-585`), and my model confirms it is lossless. **But** the wording is still ambiguous (C-2), and the consequence stated for the drive is false (C-1). |
| C-2 | Cut pre-declared with arithmetic | **Partial.** The two costed bullets check: 454×112×4×2×2 = 813,568 cases, and about 1.3×10⁵. My model measures 800–1,015 CCK per case, so about 1,000 is conservative. **The re-arm scenarios and lengths 4–7 have no cost** (C-3). |
| m-1 | WinUAE take, store and finish anchors | **Verified**, `:770-772` |
| m-2 | Four new fields | **Verified**, `:978-980` |
| m-3 | Suspend sweep parameters | **Verified**, `:741-743` against `rev4.c:201-204` |
| m-4 | `pending` counts write words only | **Applied** (`:628-631`), but the clause can never be true (m-1) |
| m-5 | `am_status_t` shape, `const` | **Verified** against `am_chipset.h:3420-3421`. The "untouched" contract is not restated (m-3). |
| m-6 | AHRM file path | **Verified**, `:439`, `:649`, `:701`; lines `433-435` and `552-554` are exact |
| m-7 | `cpu_memory_cycle_exact` qualifier | **Verified**, `custom.cpp:12539` |
| m-8 | ADR-0061 D5.2: a re-armed write continues its run | **Text applied** (`0061:482-485`), **but false in most phases** (C-1) |
| A3-B1 | Corrected in A1 and ADR-0061 | **Verified**, `0061:372-377`, `:751`, `:782-785` |
| A3-B3 | A1 item 4 now points to ADR-0061 | **Verified**, `0031:530-533`, which now defers to I-DM5 (`0061:82`) |
| A3-C1 | Clock phase settled; run continuity | **Partial.** The phase is settled; the continuity is not true (C-1) |
| A3-C6 | Read words are not pending | **Verified**, `0031:628-631`; `0061:519-527` |

## My independent model

- **Where:** `…/scratchpad/g2a5/m5.c`. It skips from event to event, is exact, and shares no code with the session's sweeps.
- **What it covers:**
  - PAL and both NTSC parities;
  - both drive-versus-tick orders;
  - three orders inside the tick: slot then boundary; boundary then slot with the start boundary 112 CCK later; boundary then slot with the start boundary taken immediately;
  - both readings of the run condition: R1, the clock starts only at a serializer start; R2, it starts at write arming;
  - a drive that follows ADR-0061 D4.1: it stores a presented word, ends its run on "writing, nothing presented", and feeds reads when not writing.

| scenario | cases | lost / dup / reorder / underrun / DSKBLK wrong | notes |
|---|---|---|---|
| A: one write, lengths 1–7 and 12, every arming CCK over a line pair, every phase | 14,676,480 | **0** | Both readings, all three in-tick orders |
| B: write re-armed as a write, all line and clock residues | ≈ 100 M | **0** | **A run end mid-write in ≈ 94 %** (12,253,696 of 12,985,056 in the main order) |
| C: disarm, then arm a write 0–300 CCK later | ≈ 780 M | **0** | |
| D: write → read → write, and a suspend spanning a re-arm | 167 M | **0** | The clock stops after the presented word |
| E: drive at 108–116 CCK against the serializer at 112 | 457,632 | P = 111: 5,448 cases duplicate; P = 113: 5,448 cases lose words | Confirms `0031:642-643` |
| E: LENGTH 0 write, and LENGTH 0 re-armed while active | 2 | **0** | 65,536 words |
| E: R1 against R2 | 25,424 | **0** | **DSKBLK's instant differs in 25,200 cases, by up to 111 CCK** |
| Everywhere | — | **`pending` ≠ `writing`: 0 times** | |

## BLOCKING

None.

## CONDITIONS

### C-1: A re-armed write is not continuous for the drive (`0031:632-633`; ADR-0061 `:482-485`, D7.1(d) `:585`)

**The claim.** *"`writing` stays 1 across a write re-armed while active, so a drive recording a run sees a continuous write (ADR-0061)."*

**What actually happens.**
- The re-arm clears the FIFO and `dsk_wstarted`.
- The presented word finishes at its boundary.
- Until the new start (three fetches, often a line later), boundaries fall with `writing` = 1 and nothing presented.
- ADR-0061 D4.1 (`:342-345`) and D5.2 bullet 1 (`:477-479`) end the run at such a boundary, and the new words land after a hole.
- My model sees this in about 94 % of re-arm phases.
- The revision 5 sweep never checks contiguity across a re-arm: it checks lost, duplicated and reordered words only (`rev5.c:22-25`).

**Fix.**
- Replace the sentence: `writing` stays 1, but in most phases one or more boundaries present nothing before the first new take, and ADR-0061 decides what the drive does with them.
- Carry this to ADR-0061: D5.2's "continues the run" and D7.1(d)'s expectation of it.
- Add a Register row: owner R0462, trigger "a guest re-arm mid-track losing a sector".

### C-2: The clock's start and step order still allow readings with different timing (`0031:578-586`)

**Two readings of the start.**
- *"When it runs. While a write is active … or a word is presented"* read literally starts the clock at arming (R2). Then a start never finds it stopped, and the *"boundary at that instant"* rule never applies.
- The sweep implements R1 instead.
- Both readings are lossless, but DSKBLK differs in 99 % of cases, by up to 111 CCK. A1.5's oracle must match *"case by case"* (`:814-815`).

**The order inside the tick is not stated.**
- The rule does not say whether the slot step comes before the boundary step inside `am_chipset_tick`.
- The revision 5 sweep's orders {2,1,0} and {1,2,0} set the counter after the boundary step (`rev5.c:62-65`, `:97-99`). Their first boundary therefore falls 112 CCK after the start, not "at that instant".
- My model shows a different mean timing: 1,014 CCK per case against 902.

**Fix.**
- Write: *"The clock is started only by a serializer start that finds it stopped; once started it continues while a write is active or a word is presented."*
- Write: *"Within `am_chipset_tick`, the slot step precedes the boundary step."* The oracle uses that order.

### C-3: The re-arm scenarios, which never leave `verify`, have no cost (`0031:830-837`; state file `:54` "≈ 33 s")

**What the arithmetic covers.** The 33 s is only 28 s plus 5 s. It omits lengths 4–7 (about 0.6 s) and both re-arm scenarios.

**The literal cost.** Read as "every seventh arming CCK, offset and phase" over the revision 5 sweep's ranges (227 arming CCK, offsets 200–1700, 8 disarm gaps, lengths 1, 3 and 12, 2 orders):
- write re-armed while active: about 681,000 cases × about 1,900 CCK ≈ **45 s**;
- disarm, then arm: about 5.4 M cases × about 2,000 CCK ≈ **376 s**.

Read instead as every seventh of the sweep's already-sampled values, it costs a few seconds. The text allows both readings.

**Fix.** Give case counts and CCK for each re-arm scenario, show that the total fits 60 s, and correct the state file's figure.

### C-4: Writes at 100 and 120 CCK are ill-defined, and A1.3 overstates the revision 4 sweep (`0031:733-740`, `:824-828`)

**The sweep.** `write_sim` runs the **serializer** at P (`rev4.c:100`, `:133`, `:148-160`). Its write results at P ≠ 112 therefore test a controller A1 does not specify: C-F3 fixes the serializer at 112 CCK.

**The test plan.** A1.5 asks for "both directions" at 100 and 120 CCK. By A1's own statement (`:642-643`), and by my run E, a bench drive at 111 or 113 CCK already duplicates or drops words.

**Fix.**
- A1.3: state that the write results at P ≠ 112 model an equal-period serializer and are not evidence for the fixed-112 rule.
- A1.5: vary the period for **reads only**, or have the oracle predict the duplicates and drops.

## MINOR

- **m-1.** `pending`'s second clause, `dsk_fifo_n > 0` in the write direction, can never be true. Every arming and disarm clears the FIFO, completion needs it empty, and a DSKLEN write is the only way the direction changes. So `pending` ≡ `writing`; my model saw 0 violations. Say so (`:628-631`), or drop the clause.
- **m-2.** Bench posture, write: with NULL storage `writing` stays 1 indefinitely and the clock never starts. Item 9 (`:665-669`) does not say so, and ADR-0061's writes-quiet stays false. Add it to item 9 and to the bench Register row.
- **m-3.** `am_chipset_disk_output`: *"and 0 otherwise"* (`:612-614`) does not restate the ratified *"`*out_word` is untouched"* when nothing is presented. Keep it explicitly.
- **m-4.** Several records still say revision 4:
  - the release document's Status (`R0464_…md:39-51`: *"revision 4 … Attempt 4 is next"*);
  - the Gate 0 H-F5 supersession note (`research_gate0.md:104`);
  - ADR-0061 `:9` *"(proposed, revision 4)"*, `:357-358` *"A1 revision 4, item 6"*, and `:383`, which cites only the revision 4 result for a claim that now also rests on the revision 5 re-arm sweep.
- **m-5.** This sentence is from revision 4, not new. `0031:555-557` says *"a length-0 write returns without starting (`:4735-4737`)"*.
  - With WORDSYNC clear, `dma_enable` = 1 (`disk.cpp:4511`). A length-0 write arm then finishes at once at `:4730-4733`, before `:4735`.
  - The `:4736-4737` return happens only with WORDSYNC set, and it leaves `dskdmaen` = READ, set at `:4705`.
  - The dissent's conclusion is unchanged; the sentence needs the qualifier.

## Architecture

- **ADR-0023 D3:**
  - Write DSKBLK stays inside `am_chipset_tick`, so no derivation point is added.
  - `disk_output` and `disk_write_state` are `const` queries.
  - `disk_input` keeps its existing DSKSYN caller of the second derivation point.
  - The decrement of `dsk_lencnt` at admission, from the drive call, is declared in item 4.
- **§16.3:** no drive call mutates `intreq`, `dsk_active` or `dsk_synced`.
- **ADR-0036 D11.7:** there is still one `dma_slot_taken` set site (`check_blitter_structure.sh:139-155`). Gate 3 must move the clock and completion out of the early returns at `am_chipset.c:5503-5513` without a fifth writer.
- **§15.6:** all new state is in `am_chipset_t`. The offsets are confirmed (`dsk_datpend` 380, `ser_per` 382).
- **ADR-0061 revision 5:** consistent on the split, the equal periods, I-DM5 and `pending`. C-1 is the one real inconsistency, plus m-4's stale labels.
- **§28.3 and §6.5:** a validated behaviour changes, so it is correctly its own release. The new query sits within the release's stated scope (`R0464_…md:88-91`). No incidental refactoring.
- **ADR form:** amending ADR-0031 remains correct. No new ADR is needed, because the clock and FIFO are the D1–D4 and D8 mechanism amended in place.
- **Residuals:** every A1.7 row has an owner and a trigger. Rows are missing for C-1's re-arm hole and m-2's bench `writing`.
- **A1.5 runnable?** The main PAL-112 grid, yes: about 23–28 s, measured. The whole `verify` set is not shown to fit until C-3 is applied.

## What is right and should survive

- **The rule set.** Gated admission, per-slot sampling, the start rule, the controller clock that keeps its phase, the DMACON-gated take, DSKBLK one period after the last take, and LENGTH 0 at 65,536. All hold across more than a billion cases here.
- **Keeping the phase** is right. Every presentation lasts exactly one period, confirmed through re-arms, disarms, direction changes and suspends.
- **The equal-period invariant** and its Register row: the stated 110–111 / 113–114 behaviour reproduces exactly.
- **The B-1 correction:** complete, accurate, and carried through the records with notes rather than rewritten history.
- **The `const` query shape**, and the pre-declared cut order for `verify`.

## Gate 3 model

**Opus**, per rule 13: new controller state and a new clock inside a ratified mechanism. Fable is not needed unless a named primary-source question comes up.

Final approval rests with Francesco. C-1 to C-4 are text and test-plan edits; if applied as stated, no re-review is needed.

**Paths**
- `/home/francesco/projects/Aminds/docs/adr/0031-disk-dma.md` (A1 at `:391-1043`)
- `/home/francesco/projects/Aminds/docs/adr/0061-drive-and-medium.md`
- `/home/francesco/projects/Aminds/releases/R0464_Disk_Controller_FIFO/docs/analysis/fifo_rule_sweep_rev4.c`, `fifo_rule_sweep_rev5.c`
- `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2a5/m5.c`, with its results in `A.txt`, `B_*.txt`, `C_*.txt`, `D.txt` and `E.txt` in the same directory
