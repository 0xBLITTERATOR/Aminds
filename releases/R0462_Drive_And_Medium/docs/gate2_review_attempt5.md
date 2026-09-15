> Reproduced verbatim as received from the `gate-architecture-review` subagent (Opus 5)
> on 2026-09-16, reviewing ADR-0061 draft revision 6 at `30983d2a`. Every finding and citation is kept.

# R0462: Gate 2 Architecture Review, attempt 5 (blind), of ADR-0061 draft revision 6

**Reviewed:** `docs/adr/0061-drive-and-medium.md` at `30983d2a`, against ADR-0031 Amendment A1 revision 6 in the same commit. I changed nothing in the repository. The one scratch model is in `…/scratchpad/g2r462a5/`.

**Model and effort, read from the settings files, not assumed:**
- This subagent ran on **Opus 5** (`claude-opus-5`), as its environment reports.
- The project's `.claude/settings.json` holds only `permissions` and `additionalDirectories`: no `model`, no `effortLevel`.
- `~/.claude/settings.json` holds `"model": "claude-fable-5-1[1m]"` and no `effortLevel`. That setting governs main sessions, not this subagent.
- **Effort is not configured anywhere, so it is recorded as unknown.** The Machine Timing override is closed and does not apply.

**Pinned sources, re-hashed.** All match the evidence files:
- WinUAE `disk.cpp` `9fa67318…`
- vAmiga `DiskController.cpp` `a7007ec2…`, `DiskControllerEvents.cpp` `ab99e9a0…`, `DiskControllerRegs.cpp` `e2d869e8…`
- vAmiga `FloppyDrive.cpp` `e30a593b…` (matches `paula_disk_data_path_g5.txt:195`)

---

## Verdict: **FAIL** (a recommendation for Francesco)

Every attempt-4 finding has been acted on, and most repairs are exact. The per-case emulator table checks out line by line. What is left is small, but two items cannot pass as conditions:

1. **The new worst-field criterion already fails with no drive at all.** The instrument it names covers a different window than the criterion states. On the Kickstart stage, with no drive, it has already read **−8,535 µs**, caused by the 5-second status prints. Decision 6 would therefore make Francesco ratify a go/no-go that fails for reasons unrelated to the drive tick.
2. **One new citation claims more than its file shows.** D4.2 cites the rev5 sweep result as keeping "contiguous positions" across re-arms. That sweep never checks contiguity, and the ADR's own D5.2 says contiguity usually breaks at a re-arm. Under §6.4 and Francesco's ruling, a citation that does not carry its claim is BLOCKING.

---

## BLOCKING

### A5-B1: the field-lead criterion is not what `lead_min5_us` measures, and the baseline already fails it

**The claim** (D4.6 `:452-464`, Register `:773`, Decision 6 `:825-832`): the smallest paced-field lead must be ≥ 0 over every paced field of the board boot and write workloads, read via `lead_min5_us`. Gate 1 "confirms that the window covers the disk workload, or defines one that does".

**What the code and ratified ADRs say:**

1. **The window is narrower than "every field".**
   - It opens at the prime, 1 s of Amiga time in (`main.c:878-883`).
   - Leads are recorded only from the 251st field after that (`am_audio_rs_window.c:62-68`, `pending = 0` before), so from about 6 s.
   - It closes at the declared Kickstart run end, t = 60 s (`main.c:942`, `:1009-1011`; ADR-0056 `:457-466`).
   - Disk activity before about 6 s and after 60 s is not covered.
2. **The baseline already reads negative.**
   - The Kickstart stage prints a status line, with a mailbox round-trip, every 5 s inside the window (`main.c:966-985`).
   - R0454's boot 4 read `lead_min5_us=-8535` with no drive (`releases/R0454_Audio_DMA_Delivery/tests/target/09-R0454a3b_boot4_ks_d8.log:45`).
   - The Gate 4 result attributes this to host timing at the prints (`gate4_result_a3.md:147-164`), and the state file records the same (`PLATFORM_INPUT_MILESTONE_STATE.md:81`).
   - So "≥ 0" can fail before the drive tick exists, and the fallback would be triggered for the wrong reason.
3. **The write workload falls outside the window by ratified design.**
   - ADR-0059 D3 places write-back stops "from the t = 65 s status onward" so that the window "never contains a stop" (`0059:221-225`).
   - The fields around a stop belong to R0463's storage path, not to the drive tick.
4. **"Gate 1 defines one that does" would change a ratified instrument.**
   - It would alter ADR-0056 D8's window and HAL code in `main.c` and `am_audio_rs_window.h`.
   - That contradicts Decision 7's "No HAL header changes" (`:840-841`), and the ADR does not say so.
5. **The owner is not sequenced.** The criterion belongs to "R0462 Gate 4", but the board disk workload exists only with R0463: its board boots are "serialised after R0462's Gate 3" (`0059:465`; D7.4 `:647-649`).

**Fix: choose one form and state it.**
- **(a)** Keep the per-field criterion, but restrict it to paced fields that contain **neither a status print nor a storage stop**, over a stated window that covers the D7.4 workloads. Then:
  - name the instrument that counts those fields: an additive counter, since `lead_min5_us` cannot exclude print fields;
  - name who adds it (R0462 Gate 3 or R0463 Gate 3);
  - record it as an annotation to ADR-0056 D8, or an amendment if it touches ratified counters;
  - correct Decision 7;
  - sequence the reading on R0463's board boot 2, in Francesco's one session.
- **(b)** Follow ADR-0052 C3's own precedent (`0052:184-190`): keep the 1.15× mean as the only go/no-go, and record the worst field as a residual with an owner and a concrete trigger (for example, an audio hold or a dropped field during a disk transfer on boot 2).

Either option is Francesco's to choose. The current text is neither.

### A5-B2: the rev5 sweep is cited for contiguity it never checks (§6.4)

- **The claim:** D4.2 `:381-386` says "every word is stored once, at contiguous positions. The R0464 sweep checks this … (`…rev4_result.txt`), and keeps it across re-arms (`fifo_rule_sweep_rev5_result.txt`)."
- **What the file checks:** only lost, duplicated and reordered words, underruns, the final length and DSKBLK after the last store (`fifo_rule_sweep_rev5.c:21-23`, `:87-107`). It has no contiguity check. Only rev4 lists contiguity (`fifo_rule_sweep_rev4.c:32`).
- **What is actually true across re-arms:** contiguity breaks in most re-arm phases. The ADR's own D5.2 (`:497-503`) and A1 (`0031:633-639`, about 94 %) say so. My model reproduces it: 2,905,782 of 3,070,455 open runs end at the pre-start gap (94.6 %).
- **Fix:** "…and, across re-arms, every word stored once, in order, before DSKBLK (`fifo_rule_sweep_rev5_result.txt`; it does not check contiguity, which a re-arm usually breaks, D5.2)."

---

## CONDITIONS

### A5-C1: Decision 4 and D4.3 still frame the emulator evidence imprecisely

- **Decision 4's cost bullet is wrong for one case.** `:817-819` says a read on a deselected **or empty** drive "waits where both emulators would complete it with zero words". vAmiga's empty case gives `$FF` bytes (`FloppyDrive.cpp:799`), as the ADR's own table says (`:406`). The bullet also leaves out the stopped case.
- **The operative question is not stated.** Both emulators **deliver words in all three cases**, so a non-sync read completes in both, every time. They disagree only on the content (table `:402-406`, verified). "Disagree in two of the three cases" (`:412-413`, `:811-813`) is true of content only. Francesco should see that on "does a read receive words?" the dissent is unanimous in every case.
- **The practical scope is useful context.**
  - For a WORDSYNC read on `$4489`, zero words, repeated `$FF` bytes and a repeated disk byte can never form the sync word, since its two bytes differ.
  - So the difference from I-DM5 is confined to non-sync reads, plus WinUAE's motor-off random bits, which could match by chance.
  - Say so, marked as this review's reasoning.
- **The admission is broader than the rows.** D4.3 `:398-400` says the emulators are "admitted for Paula-side behaviour under ADR-0027 A1.6(2)". That covers only row 1 (what Paula assembles with no drive). Rows 2–3 cite the emulators' drive models (`FloppyDrive::read8`, WinUAE `drive_empty`), which are excluded by ADR-0060 S6 (`0060:362`, "other drive mechanics … no"). State that rows 2–3 were consulted and recorded, not admitted.

---

## MINOR

- **m-1. `wspan_last` is missing from D3.1 and D3.2.** D5.1 `:491` introduces it, but D3.1's field table (`:209-210`) lists only `wspan_first`, `wspan_len` and `recording`, and D3.2 has no row for it. D7.1(e)'s comparison is built from those fields.
- **m-2. A disarm does not always end the run.** D5.2 `:499-500` and D7.1(d) `:605-607` expect a disarm to decode its run. My model finds cases where a disarm followed by a write armed ≤ 112 CCK later keeps the run open:

  | write armed after the disarm | runs that continue |
  |---|---|
  | 0 CCK | 36,979 of 676,839 |
  | 112 CCK | 10,554 of 676,839 |
  | 150 or 300 CCK | 0 |

  The clock restarts inside the presented word's period, and the drive boundary sees a new word. D4.1's generic rule handles this correctly; only the example list and the test's expectation need a qualifier. (`g2r462a5/run_continuity_result.txt`)
- **m-3. One residual, two owners.** The "positions passed over keep old content" row is owned by Platform Input here (`:765`) and by R0462 in A1.7 (`0031:958`). Align them.
- **m-4. Decision 2's Cost bullet is mis-indented** (`:800`, six spaces), so it renders under "Alternatives".
- **m-5. Alternative M names only one cost.** `:690-693` gives the controller read clock. The other route, the drive layer injecting words it does not physically produce, would leak Paula's behaviour into the drive (§14.2). Name both.
- **m-6. D7.1(b) wording.** `:590-591` still says "ADR-0055 D5's eleven cases" without D3.6's "re-derived" (`:322-325`). `compose()` uses `am_machine_init` (`test_disk_sense.c:124-127`), so every DF0-selected `$38` assertion becomes `$28`, not only `:384`.
- **m-7. The Status is stale.** `:10-13` still narrates the pairing of attempts 3 and 4.

---

## Attempt-4 findings: claimed repair vs actual text

| id | claimed | actual in revision 6 | status |
|---|---|---|---|
| A4-B1 | Per-case table, both zero for deselected, admission named, §6.5 grounds | Table `:402-406` is exact against `disk.cpp:4209-4217, 4245-4277, 4299, 4310, 4657-4660, 4666-4668`, `DiskController.cpp:283-286, 383-406` and `FloppyDrive.cpp:799, 811-812`. Grounds `:412-417`. Hypothesis row `:81` and Register row `:763` match | **repaired**; Decision 4 cost and framing, admission scope → A5-C1 |
| A4-B2 | Field lead via `lead_min5_us`; profile ruled out; Gate 1 confirms the window | `:452-464`. Citations `main.c:895-907`, `am_audio_rs_window.h:66`, `CMakeLists.txt:236-241` verified. **The window, in-window prints, ratified stop placement and ownership do not support the criterion** | **new blocker A5-B1** |
| A4-C1 | Pre-start gap ends the run; D7.1(d); Register row | `:497-503`, `:603-605`, `:765`; confirmed at 94.6 % by my model | **applied** (m-2, m-3) |
| A4-C2 | `wspan_last`; seam after it | `:490-493` | **applied** (m-1) |
| A4-C3 | Ordered events, named query, no chipset→drive call, replacement left to the amendment | `:470-480` | **applied** |
| A4-C4 | `$38` default; re-derived cases | `:317-325`; `am_chipset.c:3273` and `test_disk_sense.c:384` verified | **applied** (m-6) |
| m-1 | A1 labels; rev5 cite | `:9`, `:361`; rev5 cite over-claims | applied; **A5-B2** |
| m-2 | D3.1 wording | `:196` | applied |
| m-3 | Clause (2), not (3) | `:717`; script clauses (2)/(3) verified | applied |
| m-4 | node0110 is itself external-drive text | `:237`; `ahrm_disk_nodes.txt:469` verified | applied |
| m-5 | `generation` = 0 has no meaning | `:545`; `0059:566-567` verified | applied |
| m-6 | Decision 2 cost | `:800-802` | applied (m-4 formatting) |
| m-7 | M's cost is extending A1's clock | `:690-693`; A1 item 4 `0031:528-531` leaves reads to ADR-0061 | applied (m-5) |

---

## Revision 6's new or changed text

| item | finding |
|---|---|
| D4.3 table, I-DM5, K and M | Table exact. Decision 4 cost and framing, admission scope (A5-C1); M's second route (m-5) |
| Field-lead criterion | A5-B1 |
| Re-arm pre-start gap, run ends | Correct and measured. Disarm then quick arm (m-2) |
| `wspan_last` and the seam | Sound: the seam is correct whatever ended the run. Field and reset tables incomplete (m-1) |
| Fallback constraints | Sound and complete for what a fallback must preserve; its own Gate 2 is required |
| `$38` default, re-derived ADR-0055 cases | Correct against `am_chipset.c:3273` and the composed test machines (m-6) |
| New Register rows | All have owner and trigger. Owner mismatch with A1 (m-3); cost row inherits A5-B1 |
| Decisions for Francesco | Decision 4 (A5-C1) and Decision 6 (A5-B1) need repair; Decision 7's "No HAL header changes" is at risk under A5-B1(a). The rest are complete and explained |

**New or changed citations checked and correct:**
- `ahrm_disk_nodes.txt:469`
- `am_chipset.c:3272-3273`; `test_disk_sense.c:384`
- the WinUAE and vAmiga anchors above
- `main.c:895-907`; `am_audio_rs_window.h:66`; `CMakeLists.txt:236-241`
- `0052:184-190`; `0059:567`; `0060:362`
- ADR-0027 A1.6(2) (`0027:726-734`, "chipset behaviour")
- A1 item 6 (`0031:633-639`)

**Failing:** `fifo_rule_sweep_rev5_result.txt` for contiguity (A5-B2).

---

## What is right and should survive

- **The per-case emulator table.** It is exact, anchored and pinned, and it is the right form for the evidence.
- **I-DM5 as an interpretation resting on §6.5**, with a hardware trigger, not on non-determinism.
- **The controller/drive split.** A write completes whatever the drive does; there is no read call while writing; the equal-period invariant is registered.
- **Run ends at the re-arm gap, and the seam after `wspan_last`.** Together they close the decoder's edge cases.
- **The fallback's event-order constraints**, with its own Gate 2.
- **The sense value crossing as a value** with the `$38` bench default. No `bus->drive` dereference outside the bus, and both coupling directions are checked.
- **Unchanged and still sound:**
  - D1's caller-owned medium;
  - D3's machine-component placement and DRESB reset table;
  - the ESYNC step argument, C-DM11, C-DM13 and C-DM14;
  - D5.3's cyclic whole-sector decoder;
  - D8's mapping to ADR-0059 D10;
  - the independent-vector and read-back plan.

---

## Overall judgement and the minimum that remains

The ADR is architecturally ready; its remaining defects are in how evidence and measurement are stated. The minimum before ratification:
1. **A5-B1:** reformulate the worst-field criterion as (a) or (b). The choice is Francesco's.
2. **A5-B2:** a one-sentence citation fix.
3. **A5-C1:** correct Decision 4's cost and framing, and the admission scope.
4. Apply the minors.

A sixth attempt could be scoped to those sites plus a blast-radius sweep of the words "contiguous" and "lead".

## Gate 3 model

**Opus**, per rule 13: a new machine component, a reset mapping and an MFM codec. Fable is not needed unless Francesco wants primary-adjacent evidence on I-DM5; then use `gate-deep-investigation` for that one question.

**Final approval rests with Francesco.**

Files:
- /home/francesco/projects/Aminds/docs/adr/0061-drive-and-medium.md
- /home/francesco/projects/Aminds/src/hal/rpi4/am_audio_rs_window.c
- /home/francesco/projects/Aminds/src/hal/rpi4/main.c
- /home/francesco/projects/Aminds/releases/R0454_Audio_DMA_Delivery/tests/target/09-R0454a3b_boot4_ks_d8.log
- /home/francesco/projects/Aminds/releases/R0464_Disk_Controller_FIFO/docs/analysis/fifo_rule_sweep_rev5.c
- /tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2r462a5/run_continuity.c
- /tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2r462a5/run_continuity_result.txt
