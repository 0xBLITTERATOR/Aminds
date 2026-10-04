# ADR-0071 — blind Gate 2, attempt 1

Reviewer: the `gate-architecture-review` subagent on its frontmatter default
(Opus 5.5, effort high), escalated by the orchestrator (a numbered ADR that
changes what the guest observes — a rule-14 deviation from Gate 0's Sonnet
decision, recorded under C12), blind, on 2026-10-04 against the draft at
`f01d4370`. Recorded verbatim below (extracted from the subagent's own final
message, not retyped), followed by the dispositions.

---

# R0529 — ADR-0071 "The disk swap as an event in Amiga time": Gate 2 Architecture Review, blind, attempt 1

**Model in force: Opus** (`claude-opus-5-5`, the subagent's frontmatter `model: opus`). **Effort: High.** That value comes from `~/.claude/settings.json` (`modelSettings.claude-opus-5-5.effortLevel: "high"`). The repository's `.claude/settings.json` sets no model and no effort. The Machine Timing override is closed and does not apply. Nothing fell back during this review.

**Rule-14 note.** R0529's Gate 0 chose Sonnet for every Gate with no escalation (`R0529_Disk_Swap_Amiga_Time.md:15, :64`). The ADR draft says the same (`adr_0071_draft.md:3`). This Gate 2 ran on Opus because the invoking session escalated it ("a numbered ADR that changes what the guest observes"). That is a model switch outside rule 13's two channels. R0529's documents must record it as a deviation, with its reason (C12). I have not re-argued Gate 0's decision.

**Scope.** This is a blind review of the tree at `f01d4370`. I did not read any other release's `gate2_blind_review_*.md`, and I edited nothing.

---

## Verdict (recommendation; the approval is Francesco's)

**PASS WITH CONDITIONS (C1–C12).**

The design is right, and it is the Amiga-native choice:
- The swap becomes eject, then N fields of empty drive, then insert, using drive-model states that already exist.
- `src/machine/` is untouched, and A2's lend, persist-before-load and refusal are kept.
- Every quotation I checked is exact. Code citations are accurate, apart from the one paraphrase in C1.

No finding changes the design. Some are errors in the specification that would stop Gate 3 as written (C2, C3). Others are bounds the floor's derivation leaves out (C4, C5), a test premise that is wrong (C6), a backward cross-release dependency (C7), and sitting details (C8, C9). C1 and C10 must be fixed in the text before ratification.

---

## 1. What is genuinely new

- **A host-side event that takes Amiga time between two machine-facing steps.** Until now every swap ran inside one boundary. Here the lend (A2.D1) lasts across N field boundaries while the bus process runs with no medium.
- **A new guest-observable regime.** The empty drive used to be reachable only after a failed load or a boot with no diskette. It now appears on every swap, so two existing interpretations become part of normal operation:
  - R-SW-WRITE-EMPTY (a write with no medium completes).
  - **I-DM4** (no INDEX pulse without a medium). The ADR does not name I-DM4; see C10(d).
- **A new portable HAL unit** (`am_disk_swap`) that only counts and calls nothing. A2.D3's rule that the driver is the only caller is untouched.

---

## 2. Priority order (§7.3, v2.0)

- **Historical Fidelity.** A matches the sourced hardware sequence:
  - DSKCHANGE* goes low on removal and stays low until a diskette is in *and* a step arrives (AHRM node018F).
  - RDY*, with the motor on, means a diskette is installed (node0110).
  - B is the user's procedure (RKRM node00E7), not a mechanism.
  - I spot-checked eight quotations against the pinned nodes: all exact. Per-node hashes: 23/23 OK.
- **Architectural Correctness.** No machine change. The unit has one owner (`[driver]`, bus thread). The insert keeps the existing disk-step place after the port boundary and /KBRST (§17.3).
- **Performance.** The cost is one counter per field plus an insert of about 5 ms below one field (A3.2 (4)).
- **Maintainability and Reproducibility.** Deterministic: counted in boundaries, never host time. /KBRST cannot rewind the count.
- **Scanline determinism** is not touched. Oracle ε = 0 cannot move, and is honestly recorded as *not evidence* for this release.

---

## 3. Boundaries touched

| boundary | touched | how |
|---|---|---|
| §14.2 Layer Responsibility | yes | The sequencing stays in the driver; the unit only counts (spec §9 item 1). Correct. |
| §14.3 No Leakage | no | The unit names no machine, card, UART or `am_disk_io` identifier (row (16)(b)). |
| §14.4 HAL boundary / §6.3 | **yes** | What the guest observes at the drive changes in *time*. A numbered ADR is correctly required. |
| §15.6 State Ownership | yes | The lend now spans N fields under A2's Decision 3 reading (one owner at every instant). Verified in code: `am_disk_io.c:65-67` publishes only the frame while lent, `:303-304` aligns `card_seq`/`retry`, and `:193-196` makes persist return early. G9 holds by construction. |
| §16.2 Component Isolation | no | |
| §16.3 No Hidden Coupling | minor | The unit keeps a pointer into the catalogue (`am_disk_select_t::name`, filled once at boot). This is documented (spec §2.4). It is safe: `take` only moves `current`; the entries never change. |

---

## 4. Findings against the checklist

### 4.1 Citations (check 1)

**Verified exact:**
- ADR-0068 A2 at `:967`, `:997`, `:999`, `:1006`, `:1010`, `:1023` (the source itself lacks a comma in "refusal and failure outcomes the same prints"), and `:1095`.
- ADR-0059 `:1372-1378`, `:1496-1503`, `:1511-1516`. The cited ranges end one line early, but the quotations are exact.
- ADR-0061 D6 `:595`, `:598-606`; ADR-0070 `:205`, `:248-250`.
- Code: `main.c:2288-2360` (sha `99b9cc80…` ✓); `am_drive.c:303-317, 369-373, 524-529, 646, 854-856, 949, 974-1002, 991-994, 1023-1072`; `am_disk_io.c:58-67, 110-112, 193-196, 297-304`; `guest.c:927-942, 954-958, 983-986`; `refexport.c:211, 256, 257-277, 265, 448-456`.
- Logs: `r0525_B.log:73, 102, 119, 122…163`; the stop range 707.5–712.8 ms.
- The pinned R0525 text: `git show 1a040dfa:… | sed -n 2288,2360p | sha256sum` = `15737fa1…` ✓.
- X2 and X3 log numbers match the ADR's tables.

**C1 (fix before ratification) — Context 9 overstates what A2 says** (`adr_0071_draft.md:20`). The draft says *"A2's own text says the change of what the board does is a numbered ADR-0071 (`:969`, `:1095`)."* A2 does not say that:
- `:969` reserves "ADR-0071" for a *different* hypothetical: the second buffer with a changed failure outcome.
- `:1095` gives the reasons ADR-0071 was *not* owed ("no new observation by the machine or the guest…"). It supports this ADR only by contraposition.

The conclusion itself stands on Manifest §6.3 alone. Two fixes:
- Reword to what A2 does say, as the release document already does (`R0529…md:14`: "names it only hypothetically for a change that was not made").
- Add A2 `:969` and `:1095` to §Amends, with an annotation that 0071 is now this ADR, so a future second-buffer decision takes the next free number. Otherwise A2's text will name the wrong ADR.

Under Francesco's §6.4 ruling this has to be repaired before ratification. I have not classed it as fabricated because the quotations are exact and the claim is a recoverable contrapositive.

### 4.2 Does the design eliminate the crossing? (check 2)

I constructed these cases:

- **Gesture during an in-flight write.** The eject decodes the sectors wholly inside the run (`am_drive.c:1064` → `end_run`). The rest of the write completes into nothing (`:949` gates the store on `medium != NULL`). G4 holds and nothing crosses — **provided the remaining transfer ends before B0+N.** See C4.
- **Write armed *during* the interval and still running at the insert.** After the insert, the drive stores the remaining words into B's resynthesised track and decodes whole sectors into B (`am_drive.c:511-545`, `:432-475`; the path of Gate 0's G2). A survives this, and B can receive a crossing. D8's row "the guest's writes go nowhere" (`adr:57`) and Consequences "The card: nothing crosses" (`adr:127`) do not name this case. See C5.
- **Gesture during the interval.** Refused before any machine-facing call; `current` restored. Correct. `take` advances `current` (`am_disk_select.c:167`), and the restore puts back exactly the earlier value.
- **/KBRST during the interval.** The reset ejects nothing (`am_drive.c:646`; the comment in `main.c` at ks_field confirms it). The count is the unit's, so the insert stays at B0+N. Correct.
- **Load failure.** A load can happen only at a gesture, and gestures are refused during the interval. At the gesture the drive is left empty and not armed. The next gesture recovers: eject of an empty drive returns AM_OK, `io_publish_step` returns early on `lent`, and load succeeds. Traced in `am_disk_io.c:131-143, 283-305`. Correct.
- **Sectors outstanding.** Persist fails, `retry=1`, the same diskette is reinserted, nothing is armed. Unchanged. Correct.
- **Power cut during the interval.** G9 holds by code, so the outgoing file holds every sector committed up to the eject's persist and the incoming file is untouched. Correct.

**Is the floor's derivation honest?** Yes, as a measurement on the model: labelled [inferred], with R-SW-POLL. But it is stated more broadly than measured. See C4(b).

### 4.3 Is A what a real A500 shows? Is the loss acceptable? (check 3)

- DSKCHANGE* and RDY*: sourced.
- A write with no medium: an interpretation, honestly registered (R-SW-WRITE-EMPTY).
- The motor: the model leaves it as software set it. No source says otherwise, and only RDY* and INDEX can show it to the guest. INDEX without a medium is I-DM4, an interpretation the ADR does not name (C10(d)).
- "The in-flight write is lost": nothing written after a physical removal can reach the removed diskette. The model's *lost, never torn* differs from hardware's probable torn sector, and D8 says so (`adr:60`).

**Is the loss acceptable under the persistence rule?** Yes. Every sector committed to the medium reaches the card; the lost words never reached any medium; and today's code loses them too (from A), while also corrupting B. A is a strict improvement.

However, Q1 says "exactly as pulling the diskette would" (`adr:158`), and Consequences calls it "the hardware-faithful outcome". The corpus says nothing about the interrupted diskette (Gate 0 S2.2). See C10(b).

### 4.4 Consistency with A2 and the exporter (check 4)

- **A2.** Lend, persist-before-load, the published frame and one writer per word are all consistent. I1, I2, I3 and I6 hold across N boundaries: I3's "no function scans between them" stays literally true, because persist returns at its first test.
- **Exporter.** The two-event form works with no change: after `disk eject`, `inserted` is NULL, so `disk insert` loads into a buffer the drive does not hold, ejects nothing and inserts (`refexport.c:256-277`).
- The remaining divergences are honestly registered under R-0070-SWAP: the board's count against `s->field`, and the order against /KBRST (the board inserts after /KBRST; the exporter applies disk events before it).
- **Not considered (note N1):** using the existing monotone count `bus.fields_closed`/`watch.fields` (`guest.c:932`, already ADR-0070's board key, agreeing with `s->field` except after two-wrap steps) for the printed field. It would bring the printed lines closer to R-0070-SWAP's comparison without a third count. Reading it from main.c may be ruled out by ownership, but §7.5 wants it listed as an alternative considered.

### 4.5 R0525's frozen `disk_io_diff` (check 5)

**This is a legitimate retarget, not a weakening.**
- The assertion file, `test_disk_io_diff.c`, is unchanged. Only the *input* of one extracted function moves, from live text to text pinned by hash.
- CLAUDE.md places such an amendment "where the assertion lives" when a ratified change makes the old assertion false, and A2 `:1023`'s "no behavioural difference" is exactly what ADR-0071 Amends 6 retires.
- The chain stays closed: R0525's test shows pre-A2 ≡ R0525's frozen swap; T-DIFF-Z shows R0525's frozen swap ≈ the new swap, apart from the four listed intended differences.

**C7 — the pinned copy is in the wrong release.** Spec §6 stores `ks_disk_swap_r0525.inc` in **R0529's** `tests/host/ref/` and has R0525's script read it (`swap_interval.md:256, :272`). That makes a frozen release's test depend on a later release's directory. R0525's own `ref/` already holds its pinned baseline (`ks_disk_head.inc`).
- Fix: pin the copy in `releases/R0525_Disk_Image_IO/tests/host/ref/`, put a header note in `extract_new_driver.sh` citing ADR-0071 and stating that live coverage of `ks_disk_swap` moved to T-DIFF-Z, and have R0529 reuse the file by path.
- A smaller alternative Gate 1 may prefer: leave R0525's directory untouched and retarget at the root `CMakeLists.txt` call (`:2326`), passing a pinned `1a040dfa` copy of `main.c`. Live coverage of the three adapters would then rest on T-DIFF-Z's zero-swap run.

### 4.6 Checks, mutants, tests, sitting (check 6)

**C2 — row R10 (n) contradicts the spec's own code.**
- R10 (n) allows `AM_DISK_SWAP_INTERVAL_FIELDS` in `main.c` "only in the init call and in the `_Static_assert`" (`swap_interval.md:215`).
- The specified driver uses it twice more, in `put_dec(...)` (`:149` in `ks_disk_swap`, `:173` in `ks_swap_boundary`).
- So the amended check fails on the real tree (control N1), and the mutation runner cannot pass.

**C3 — T-SEQ's sweep over N cannot match exact print texts.**
- Those same two prints show the macro (100), not the unit's interval. T-SEQ (`:252`) initialises the unit for every N from 26 to 120 and expects exact lines, so for any N other than 100 the line reads "empty for 100 fields … at field F+N".
- The seven pinned functions include no `interval` accessor. Fix: add an eighth function, `am_disk_swap_interval()` (update row (16)(c) and S11/S12), and print through it. That also resolves C2.

**C6 — T-ROM's phase sweep rests on a false premise** (`:268`).
- "Twenty-five consecutive values of k (the guest's idle poll is 25 fields, so the phase … is swept completely)": the snapshot is at field 711, with write bursts starting at 712 (`r0529_x3_rom_interval_sweep.log:2`). So k = 3…27 is the *active* state, not the idle poll that X2 measured with the motor off.
- Gate 0 itself asked for an idle-phase sweep (`gate0_research.md:168`, S4.4 (4)).
- Fix: add 25 consecutive phases from X2's idle snapshot (field 6,000) at N = 26, asserting at least one DF0 select during the interval and a crossing of 0 for a later write. Correct the sentence.

The rest is implementable and honest:
- Rows (16) and R10 (f), (h), (i), (k)–(o), apart from (n).
- S01–S25 and N1–N3, with the gaps of §4.3 listed.
- T-U, T-X and T-DIFF-Z (quiet window, four intended differences, coverage counters).
- T-V V1–V12.
- The guard readings: `check_board_hash.sh` (7) and (10) and `check_rpi4_boot_image.sh`'s load clause do not count the swap's insert. I verified that they pass unedited by reading them.

**C8 — the sitting's build pin and step 6.**
- (a) The boot diskette is the build-time `AMINDS_DISK_IMAGE`, default `Wb13_1.adf` (`src/hal/rpi4/CMakeLists.txt:246-247`; `main.c:1755`). The card will hold only `wbtest.adf` and `swapb.adf`, so `r0529-bench` must be built with `-DAMINDS_DISK_IMAGE=wbtest.adf`, or boot fails to an empty drive. Spec §7.8 and §8 do not say this.
- (b) Step 6 (`:304`) says "after the return" but gives no return gesture. With DOS buffers pending, a "You MUST replace volume" requester is the expected, faithful outcome. The step must say: do the gesture once more to bring back `wbtest.adf`, do not press Cancel, then `dir df0:`.
- (c) The ADR admits that a guest writing stale buffers after the insert writes B "as on hardware" (`adr:62`), yet step 6's criterion "`swapb.adf` must be unchanged" makes any change a failure. State how a step-6 change is attributed: changed sectors by position and hash against what the guest wrote; a finding to analyse, not automatically a fail.

**C9 — the sitting's protection against R-SW-BURST.** An unexplained burst spaced more than 100 fields apart would now make real swaps. Add to the run sheet: if more `disk change requested` lines appear than gestures made, stop gesturing and say so. On safety: no immediate swap happens before step 6, and step 6 is optional and uses copies. Safe.

### 4.7 Smallest Correct Change, No Magic, §28.3 (check 7)

- **Smallest Correct Change.** One unit, four paths, no change to `am_disk_io`, `am_disk_select`, storage, machine or exporter. The `current` quirk on early return is rightly left alone.
- **No Magic.** The constants carry their clauses. But the floor has a **second constraint that is not derived** (C4(a)).
- **§28.3.** The field count on the lines is the instrument this release needs anyway (two field numbers 100 apart). That it also serves R-SW-BURST is incidental, so it belongs here. Investigating the burst is rightly excluded.

**C4 — the floor's derivation is incomplete.**
- (a) DSKLEN's length field is 14 bits (AHRM node0192: "13-0 LENGTH"), so the longest DMA write is 16,383 words × 112 cck (`AM_DRIVE_WORD_CCK`) = 1,834,896 cck = **25.91 PAL fields** (`AM_TIMING_CCK_PER_FRAME_PAL` 70,824). D8's "raises `DSKBLK` at its natural end — its words are stored nowhere" holds only if N fields cover what is left of the transfer. N = 26 happens to cover it, by about 6,600 cck (1.9 ms). That bound is coincidental and unstated.
  - Fix: state it in D2(b) as a second floor, `ceil(max DSKLEN × word time / field)` = 26 on PAL (it would be 31 with NTSC fields). Have `AM_DISK_SWAP_FLOOR_FIELDS` be the maximum of the two, or assert it. Add a T-X case: a 16,383-word write ejected one word in, N = 26, B untouched.
- (b) D2(b)'s "an interval of 26 or more always contains a poll" (`adr:30`) is measured only for an **idle** guest (motor off). R0525's actual state was motor on, DMA not armed (`r0525_B.log:119`). Qualify the claim; active states rest on X3 and T-ROM points.

**C5 — the write that runs across the insert.** Add it to D8's interval row and to "What the model cannot prevent": a write armed during the interval and still in flight at the insert reaches B by the drive's own mechanism, as a write gate active at insertion would. Characterise it in T-X: write armed at B0+N−1 → B gains its whole sectors; same with the guest sampling first → none. Narrow Consequences "nothing crosses" accordingly.

### 4.8 Register and decisions (check 8)

Every row has an owner and a trigger. R-SW-INSERT-STOP and R-SW-WORKBENCH (in the ADR, not in the release document's table) have both too.

**C10 — text precision before ratification.**
- (a) Context 5 and D8 cite RKRM `TD_CHANGESTATE`, the change counter and `ETD_UPDATE` without the edition caveat Gate 0 recorded (`gate0_research.md:21`: Release 2 / V36+ text; the target is 1.3). Carry it over.
- (b) Q1 "exactly as pulling the diskette would" (`adr:158`) and "the hardware-faithful outcome" (Consequences): reword to "the words after the removal reach no diskette, as on hardware; what a real drive leaves in the interrupted sector is not documented (the model: lost, never torn)".
- (c) The release document's register table lacks R-SW-INSERT-STOP and R-SW-WORKBENCH. Align it with the ADR.
- (d) Name I-DM4 beside R-SW-WRITE-EMPTY as an interpretation the interval now exercises routinely. Its trigger, "software timing INDEX with no disk", can now fire.

**Q1–Q4 are framed honestly**, with the consequences of each alternative: B and C need a published motor state and an unbounded wait; Q3 explains why queueing is worse; Q4 says what is lost if declined. Apart from the wording in C10(b), the framing is fair.

### 4.9 Conditions not covered above

- **C11.** In `docs/gate0_scratch/nodes/SHA256SUMS`, the manifest lists a hash of itself, so `sha256sum -c` always reports one failure (all 23 nodes are OK). Drop the self-line.
- **C12.** Record this Gate 2's model as a rule-14 deviation in R0529's documents: Opus/High against Gate 0's Sonnet decision, with the invoker's reason. The ADR draft's line 3 and Gates row (`R0529…md:97`) currently say Gate 2 runs "Sonnet default, no escalation".

---

## Conditions summary

| # | must be done | where | when |
|---|---|---|---|
| C1 | Context 9 reworded to what A2 says; A2 `:969`/`:1095` annotated (0071 reused) | ADR | before ratification |
| C2 | R10 (n) reconciled with the driver's prints | spec §4.2 | Gate 1 rev. 2 |
| C3 | interval accessor (8th function) printed instead of the macro; row (16)(c) and mutants updated | spec §2.4, §3 | Gate 1 rev. 2 |
| C4 | second floor (max DSKLEN) derived and tested; "always contains a poll" limited to idle | ADR D2, spec §2.2, T-X | Gate 1 rev. 2 / before ratification |
| C5 | write running across the insert disclosed and characterised | ADR D8 / Consequences, T-X | Gate 1 rev. 2 |
| C6 | T-ROM idle-phase sweep added; premise corrected | spec §6 | Gate 1 rev. 2 |
| C7 | pinned R0525 text in R0525's `ref/` (or the CMake-input retarget), header note | spec §6 | Gate 1 rev. 2 |
| C8 | `AMINDS_DISK_IMAGE=wbtest.adf` pinned; step 6's return gesture and requester; how a step-6 change is attributed | spec §7.8, §8 | Gate 1 rev. 2 |
| C9 | burst instruction on the sheet | spec §8 / Gate 4 sheet | Gate 4 |
| C10 | edition caveat; Q1 wording; register alignment; I-DM4 named | ADR, release document | before ratification |
| C11 | SHA256SUMS self-line | Gate 0 scratch | any |
| C12 | rule-14 record of this Gate's model | R0529 docs | now |

**Gate 3 model.** No finding requires a machine change or changes the meaning of a guest-visible state, so Gate 0's recorded re-decision trigger does not fire.

---

**Files reviewed:**
- `/home/francesco/projects/Aminds/releases/R0529_Disk_Swap_Amiga_Time/docs/adr_0071_draft.md`
- `/home/francesco/projects/Aminds/releases/R0529_Disk_Swap_Amiga_Time/specs/swap_interval.md`
- `/home/francesco/projects/Aminds/releases/R0529_Disk_Swap_Amiga_Time/R0529_Disk_Swap_Amiga_Time.md`
- `/home/francesco/projects/Aminds/releases/R0529_Disk_Swap_Amiga_Time/docs/gate0_research.md`
- `/home/francesco/projects/Aminds/logs/r0529_x2_rom_poll.log`, `/home/francesco/projects/Aminds/logs/r0529_x3_rom_interval_sweep.log`, `/home/francesco/projects/Aminds/logs/r0525_B.log`
- `/home/francesco/projects/Aminds/releases/R0525_Disk_Image_IO/docs/gate4_board_sitting.md`, `/home/francesco/projects/Aminds/releases/R0525_Disk_Image_IO/tests/host/extract_new_driver.sh`
- `/home/francesco/projects/Aminds/docs/adr/0068-hal-models-at-the-barrier.md`, `0059-sd-storage-path.md`, `0061-drive-and-medium.md`, `0070-board-hash-against-host-run.md`
- `/home/francesco/projects/Aminds/src/hal/rpi4/main.c`, `src/hal/am_disk_io.c`, `src/hal/rpi4/am_disk_select.c`, `src/machine/am_drive.c`, `src/hal/rpi4/guest.c`, `tools/refexport/refexport.c`, `tests/check_component_observation.sh`, `tests/check_board_hash.sh`, `tools/check_rpi4_boot_image.sh`, `src/hal/rpi4/CMakeLists.txt`

---

## Dispositions

- **C1 — applied.** ADR Context 9 now says what A2 says: `:969` reserves the number for the second-buffer variant, `:1095` gives the reasons 0071 was not owed (used here by contraposition); the conclusion rests on §6.3. A2 `:969` and `:1095` are quoted and annotated as Amends 13–14 (the number is now this ADR's; a second-buffer decision takes the next free number). The new quotations were checked against the source with whitespace collapsed.
- **C2 — applied.** The two prints that state N now read it through the unit (C3), so R10 (n) stands and agrees with the driver; its text says "in no `put_dec(`"; new mutant S26 (spec §3, §4.2, §4.4).
- **C3 — applied.** Eighth function `am_disk_swap_interval` (spec §2.4); both prints use it; D10, D11, row (16)(c) and S11 updated; T-U and T-SEQ (1) check the printed N for every N from 26 to 120.
- **C4 — applied.** (a) ADR D2(b)(ii): 16,383 words (AHRM node0192) × 112 cck (`am_drive.h:107`) = 1,834,896 cck = 25.91 PAL fields (`am_timing.h:115`), ceil 26, margin 26 × 70,824 − 1,834,896 = 6,528 cck (the review said "about 6,600"; 31 with NTSC, `am_timing.h:116`). `AM_DISK_SWAP_WRITE_FIELDS` is new, the floor is the maximum, a `_Static_assert` in `main.c` and T-U tie it to the machine's constants, T-X (4) plays the longest write at N = 26. (b) "always contains a poll" limited to the idle guest in the ADR (D2, Alternatives, R-SW-POLL), the release document (Result 5, G7) and the spec.
- **C5 — applied.** D8 (interval row and a new paragraph, "The write that runs across the insert") discloses it, citing `am_drive.c:522-537`, `:477-484`, `:432-466`; Consequences "The card" narrowed; T-X (5) characterises it, with and without the guest sampling first. I added register row R-SW-INSERT-WRITE (owner and trigger), which the condition did not ask for.
- **C6 — applied, one inference flagged.** Premise corrected (k = 3…27 is the write-burst state; log line 2). Idle-phase sweep added: 25 phases from X2's field-6,000 snapshot at N = 26, asserting a DF0 select in the interval and a crossing of 0 for a later write. X2's idle guest writes nothing, so the later write comes from X3's scratch image with its first write delayed by a CLI wait (Gate 3 picks and records the command); that the delay keeps the poll at 25 is [inferred] and asserted by a control run.
- **C7 — applied as chosen.** The pinned `ks_disk_swap` text goes in R0525's own `tests/host/ref/` (`ks_disk_swap_r0525.inc`), with a header note citing ADR-0071 in R0525's `extract_new_driver.sh`; the assertion file is unchanged; the script verifies the sha256 (`15737fa1…`, re-derived here: 73 lines); R0529's T-DIFF-Z reuses it by path (spec §6, ADR Consequences). Spec only: nothing is created outside R0529 now; Gate 3 does it.
- **C8 — applied.** (a) `-DAMINDS_DISK_IMAGE=wbtest.adf` pinned in spec §7.8 and §8 (`src/hal/rpi4/CMakeLists.txt:246-247`, `main.c:1430-1433`, `:1755-1761`) and in the release document's sitting outline. (b) Step 6 now says: a requester is expected, do the gesture once more after the insert line, do not press Cancel, then `dir df0:`. (c) A change of `swapb.adf` is attributed by position and hash against `wbtest.adf`'s blocks at the same LBAs, "a finding to analyse, not automatically a fail".
- **C9 — applied** in spec §8 and the release document's outline: more `disk change requested` lines than gestures made means stop and say so. Gate 4's Italian run sheet carries it.
- **C10 — applied.** (a) Edition caveat in Context 5 (quoting `gate0_research.md:21`) and in D8's eject row. (b) Q1 and Consequences reworded as the review gave; the same wording in the release document's Q1, its R-SW-LOSS row and spec step 6. (c) Release-document register aligned with the ADR (R-SW-INSERT-STOP, R-SW-WORKBENCH, R-IC-DISKCORE extended, E-IC-CITE, and the new rows). (d) I-DM4 named in R-SW-WRITE-EMPTY with ADR-0061's own owner (Platform Input) and trigger quoted.
- **C11 — done.** The self-line is removed from `docs/gate0_scratch/nodes/SHA256SUMS`; `sha256sum -c` reports 23 OK and 0 failures.
- **C12 — done.** The rule-14 deviation (Opus/high, orchestrator's escalation, reason: a numbered ADR changing what the guest observes; Gate 3 stays Sonnet) is in the ADR's header, the specification's header, the release document's top, its Gate Model Policy section and its Gates row 2, which reads "attempt 1 PASS WITH CONDITIONS (C1–C12, Opus — rule-14 deviation recorded), applied as revision 2; ready for Francesco's ratification with Q1–Q4".
- **N1 — applied.** Listed in the ADR's Alternatives: printing `bus.fields_closed` / the line watch's count. Not used, for three reasons: the HAL does not read bus fields and the accessors exist only in the hash image (`am_machine.h:538-539`, `guest.h:140-141`); it advances by two across a two-wrap step that `ks_field` sees once (`am_bus.c:113`), so F and F+N would not be N apart; and it would still not equal the exporter's `s->field`.
