> Reproduced verbatim as received from the `gate-architecture-review` subagent (Opus 5)
> on 2026-09-15, reviewing ADR-0061 draft revision 5 at `fc39d53f`. Every finding and citation is kept.

# R0462: Gate 2 Architecture Review, attempt 4 (blind), of ADR-0061 draft revision 5

**Reviewed:** `docs/adr/0061-drive-and-medium.md` at `fc39d53f`, read against ADR-0031 Amendment A1 revision 5 in the same commit. Nothing in the repository was changed. The one scratch model is in `…/scratchpad/g2r462a4/`.

**Model and effort, read from the settings files:**
- This subagent ran on **Opus 5** (`claude-opus-5`), as its environment reports.
- `/home/francesco/projects/Aminds/.claude/settings.json` holds only `permissions` and `additionalDirectories`: no `model`, no `effortLevel`.
- `~/.claude/settings.json` holds `"model": "claude-fable-5-1[1m]"` and no `effortLevel`. That setting governs main sessions, not this subagent.
- **Effort is not configured anywhere, so it is recorded as unknown.** The Machine Timing override is closed and does not apply.

**Pinned sources, re-hashed.** Every hash matches its recorded pin:
- WinUAE `disk.cpp`: `9fa67318…`
- vAmiga `DiskController.cpp`: `a7007ec2…`
- vAmiga `DiskControllerEvents.cpp`: `ab99e9a0…`
- vAmiga `DiskControllerRegs.cpp`: `e2d869e8…`
- vAmiga `Agnus.cpp`: `08e2d7b4…`

`FloppyDrive.cpp` (`e30a593b…`) was read too. It has no recorded pin; it sits in the same `db1d4e5a` tree.

---

## Verdict: **FAIL** (a recommendation for Francesco)

Every attempt-3 blocker is repaired, and most conditions are applied. Two new defects cannot pass as conditions:

1. **I-DM5's two emulator dissents misstate the pinned code.** Each emulator's claimed behaviour holds for only one of the three cases I-DM5 covers. For a deselected DF0 (the only case where the two agree), both actually shift **deterministic zero bits**. Decision 4 asks Francesco to reject WinUAE as "non-deterministic" on that false picture.
2. **The worst-field criterion names an instrument that cannot measure it.** The Kickstart build refuses `AMINDS_ENGINE_PROFILE`, the profile image compiles the governor out, and the profile only attributes cost per colour clock (CCK). It cannot report a single field. Decision 6 asks Francesco to ratify a go/no-go criterion that cannot be run.

Separately, the scratch model shows that "a write re-armed as a write continues the run" is false in about 92 % of the re-arm cases the sweep samples.

---

## BLOCKING

### A4-B1: I-DM5's emulator dissents do not match the code (§6.4)

**The claim** appears at ADR-0061 `:82` (hypothesis table), `:397-404` (D4.3), `:744` (Register) and `:793-795` (Decision 4):
- WinUAE shifts **random bits** (`disk.cpp:4245-4277`, reached at `:4660`);
- vAmiga shifts **zero bits** (`DiskController.cpp:283-286`);
- both statements are made for a DF0 that is "deselected, stopped or empty".

**What the pinned WinUAE code does:**
- **Deselected** (Aminds has no DF1–3, so they count as disabled and `(selected | disabled) == 15`): `:4666-4668` calls `disk_doupdate_read_reallynothing(cycles, false)`. That function shifts a constant 0 (`:4216`, `word |= (state ? 1 : 0)`) and calls `doreaddma()` (`:4217`), which queues each word and decrements the length (`:4165-4169`). The result is deterministic zero words, and a non-sync read completes.
- **Selected, motor on, empty:** the drive has a `trackspeed` from `track_reset` (`:1028`), so the drive loop runs `disk_doupdate_read` (`:4650`). With `isempty` (`:4299`, `:4310`) no bit is ORed in, so it shifts zeros again and calls `doreaddma`.
- **Selected, motor off:** only here does `:4657-4660` reach `disk_doupdate_read_nothing`, which shifts random bits (`:4251`).

**What the pinned vAmiga code does:**
- **Deselected:** `getSelectedDrive()` returns `nullptr` (`DiskController.cpp:157-160`), so it shifts zero bits, as cited.
- **Selected, empty:** `read8()` returns **`0xFF`** (`FloppyDrive.cpp:799`), not zero.
- **Selected, motor off, disk in:** `read8AndRotate` reads without rotating (`:811-812`), so the same disk byte repeats.

**Consequences:**
- Both claims are over-broad, the same class of defect as A3-B1.
- On the one case both emulators share (deselected), they agree with each other and disagree with I-DM5, deterministically.
- Alternative K's only ground, "random bits are non-deterministic" (`:406`, `:669`, `:794`), applies to WinUAE's motor-off case only.
- Decision 4 therefore gives Francesco a false picture of what the admitted cross-checks do.

**Fix:**
1. Give each emulator's behaviour per case, with its line anchors:

   | DF0 state | WinUAE | vAmiga |
   |---|---|---|
   | deselected | zeros | zeros |
   | selected, motor off | random | repeated byte |
   | selected, empty | zeros | `$FF` |

2. Re-argue K and M against that table, stating plainly that **both** emulators complete a non-sync read on a deselected drive with zero words.
3. If I-DM5 is kept, rest it on §6.5 (M's extra read clock, and no source) and not on non-determinism.
4. Name which admission makes the emulators evidence here. ADR-0060 S6 excludes "other drive mechanics" (`0060:362`); this is Paula-side serializer behaviour (the ADR-0027 A1 class).
5. Sweep and fix all four sites.

### A4-B2: the worst-field criterion cannot be measured as written

**The claim.** D4.6 `:444-450`, Register `:753` and Decision 6 `:803-810`: measure the longest field containing a synthesis and a decode "with the engine profile build (`AMINDS_ENGINE_PROFILE`)", and require it to fit "the governor's PAL field budget of 20 ms".

**What the code says:**
- `src/hal/rpi4/CMakeLists.txt:199-200` and `:236-241`: the Kickstart image **refuses** `AMINDS_ENGINE_PROFILE=ON`, because *"the Kickstart stage runs under the paced governor, which the profile image compiles out"*. A head step onto a dirty track needs Kickstart and a disk, so that workload cannot be built with that option.
- `include/aminds/am_engine_profile.h` (header comment) says the profile is per-engine, per-CCK-class attribution, averaged over about 1.3×10⁸ calls, and *"never a cycle-exact claim about any single call"*. It has no per-field figure.
- **The field to measure is also mis-chosen.** With the motor on, a seek re-synthesises at every step (D2.2), several per 20 ms field. So the worst field is not necessarily one synthesis plus one decode.

**Fix.**
- Use an instrument that exists in the paced Kickstart image: the per-field lead in µs, negative on overrun (`src/hal/rpi4/main.c:895-907`, `am_audio_rpi4_field_lead`; `lead_min5_us`, *"the smallest lead in the window"*, `am_audio_rs_window.h:66`).
- State the criterion as: minimum field lead ≥ 0 over **every** field of the D7.2 boot and D7.3 write workloads on the Pi 4, measured in the same session as RTF-3.
- Gate 1 confirms the instrument's window and reporting.

---

## CONDITIONS

**A4-C1: a write re-armed as a write usually does *not* continue its run.**
- **The claim.** D5.2 `:481-485` says it continues, and D7.1(d) `:585` tests for it. A1 repeats the inference at `0031:632-633`.
- **Why it fails.** Under A1's own rules, a re-arm clears `dsk_wstarted` (`0031:491`), and the take requires it (`:596-597`). So after the presented word finishes, serializer boundaries present nothing until the next slot window refills the FIFO, while `writing` stays 1. D5.2 bullet 1 (`:477-479`) then ends the run.
- **Measured.** The scratch model reproduces `fifo_rule_sweep_rev5.c` reading B, scenario E1 (writes re-armed while active) (`g2r462a4/rearm_gap.c`). It finds such a boundary in **3,220,524 of 3,502,992 cases**.
- **Why the sweep did not catch it.** The rev5 sweep checks only stored-once, order, underruns and DSKBLK; it never checks contiguity (`fifo_rule_sweep_rev5.c:23-25`).
- **An undeclared residual.** The disk positions a write-active gap passes over keep their old content, although the write gate is physically on. The same happens for C-F2 gaps and a shut DMACON gate.
- **Fix:**
  - say a write re-arm ends the run whenever a pre-start gap occurs, and add that gap to bullet 1's list (m-1 had it);
  - change D7.1(d) to expect it;
  - add a Register row for the gap residual;
  - tell R0464's parallel review about `0031:632-633`.

**A4-C2: a saturated run's seam is off by one depending on how the run ends.**
- **The problem.** D4.1 advances `word` and then stores at it, so after a store `word` equals the last stored position p.
  - A run ended at the next word boundary (bullets 1 and 2) has `word` = p+1.
  - A run ended between boundaries (eject, a reset, SEL0\*, the motor) has `word` = p.
- D5.1 (`:472-475`) defines the seam as "`word` at the run's end", so the straddle test in D5.3 (`:507-509`) moves by one position. That can drop a valid newest sector while writes-quiet reports 1.
- **Fix:** record the last stored position (for example `wspan_last`) and define the seam as the edge between it and the next position.

**A4-C3: the fallback's shape can lose edges.** D4.6 `:456-462`:
- **A bare flag loses edges.** A "pending flag" that the drive polls misses a select-then-deselect pair falling between polls, and with it the motor latch at SEL0\*'s edge and a step.
- **The drive cannot read the flag directly.** D3.6 and D7.1(f) forbid the drive to read a chipset field, so polling needs a named query entry.
- **Lazy rotation still needs a call.** The 112-CCK read cadence still needs a call per word boundary, and the ADR names no scheduler that could make it.
- **Fix:** add these constraints: each event's resulting PB0–PB3 and PB7 levels are seen in order, not just a flag; the poll goes through a chipset query; and name what replaces the per-CCK call.

**A4-C4: the sense value has no defined default, and ADR-0055's cases change.**
- **No default.** `am_bus_drive_sense_bits` returns "the 'no drive' value" (`:319-320`) without saying what it is. It must be ADR-0055 D2's `$38` DF0 row, or bench tests change.
- **ADR-0055's cases change.** With a drive at cylinder 0, TK0\* is low, so a composed machine reads `$28` where `tests/machine/test_disk_sense.c:384` expects `$38`. D7.1(b) (`:572-573`) re-runs "ADR-0055 D5's eleven cases" as if unchanged.
- **Fix:** specify the value, and say the cases are re-derived, with every changed assertion listed.

---

## MINOR

- **m-1. Stale revision numbers.** Status `:9` says A1 is "revision 4", and D4.2 `:357-358` cites "A1 revision 4, item 6". A1 is at revision 5. D4.2's equal-period claim across re-arms should also cite `fifo_rule_sweep_rev5_result.txt`.
- **m-2. D3.1 contradicts D3.6.** D3.1 `:195-197` says the refresh reaches the drive "through `bus->drive`"; D3.6 `:321` says memory gains no `bus->drive` dereference. Re-word D3.1.
- **m-3. The wrong clause is named.** Consequences `:697-699` updates `check_disk_sense_structure.sh` clause (3). That clause counts references only (`:208-230`), so it is unaffected. The call that changes is clause (2)'s `am_cia_port_a_input_bits` third argument.
- **m-4. Both write-protect sources are external-drive text.** node0110 is itself the *"External Disk Interface Specification"* (`ahrm_disk_nodes.txt:469`), so `:486-488` is external-drive text too. Say so beside C-DM14; it strengthens the convention.
- **m-5. `generation` = 0 is ambiguous.** With no medium, `*generation` = 0 (`:525-527`) collides with a legitimate value. Say that on a future swap R0463 reads the ejected medium's own `generation`, since it owns the struct. R0463 implements no swap today (`0059:567`).
- **m-6. Decision 2's cost is incomplete** (`:780-781`). It omits `am_bus_drive_attach`, `am_bus_drive_sense_bits` and the `enter_one_cck` call.
- **m-7. Alternative M's argument is weaker than stated** (`:407-408`, `:670-673`). A1 already adds a controller serializer clock, so the honest cost is extending it to reads, not "a second new mechanism".

---

## Attempt-3 findings: claimed repair vs actual text

| id | claimed | actual in revision 5 | status |
|---|---|---|---|
| A3-B1 | WinUAE agrees in both branches; dissent removed everywhere | D4.2 `:372-377`, Register `:751`, Decision 3 `:785`; A1 `0031:708-716`. `disk.cpp:4657-4663` and `:4665-4671` verified | **repaired** |
| A3-B2 | `0031:314-320`, `0031:122` | `:40-42`; decision 9 at `0031:314-320` and decision 2 at `:122` verified | **repaired** |
| A3-B3 | I-DM5; timeout claim deleted; both dissents; alternative M | Reclassified and the timeout claim is gone (`:82`, `:385-410`, `:670-673`). **The dissents are mischaracterised** (A4-B1) | form repaired; new blocker |
| A3-C1 | A1 keeps phase; re-arm continues the run | A1 `0031:578-582`, `:632-633`. **Continuity false in about 92 % of sampled cases** (A4-C1) | partial |
| A3-C2 | Cyclic scan, cyclic inside test, seam | `:470-475`, `:498-509`, D7.1(d) `:589-590`. **Seam off by one by trigger** (A4-C2) | partial |
| A3-C3 | Participant lists | `:416-421`, `:688-689`; script `:89-92`, `:127-131` verified | applied |
| A3-C4 | Attach entry; sense bits by value; two-way checks | `:178-183`, `:312-323`, D7.1(f) `:599-603`. Default value undefined (A4-C4); leftover wording (m-2) | applied, gaps |
| A3-C5 | Worst-case field figure | `:444-450`. **Instrument cannot measure it** (A4-B2) | new blocker |
| A3-C6 | `pending` write-only; no-medium outputs | A1 `0031:628-631`; D5.4 `:519-527` | applied (m-5) |
| A3-C7 | Fallback shape, constraints, amendment | `:451-463`. **Flag shape loses edges** (A4-C3) | partial |
| A3-C8 | C-DM14; external-drive note | `:233-239`, `:743`; `:321-322`, `:588-589` verified | applied (m-4) |
| m-1 | Bullet 1 lists C-F2 and gate-shut only | `:477-479`. Drops the re-arm gap attempt 3 named | regressed (A4-C1) |
| m-2 | Drive tick only after a successful chipset tick | `:328-331`; `am_bus.c:96-107` verified | applied |
| m-3 | Generator row trigger | `:756` | applied |
| m-4 | "WORDSYNC **interrupt** … commit title" | `:350-352`; `paula_disk_data_path_g5.txt:289` verified | applied |
| m-5 | I-DM2 "set" | `:80`; `ahrm_disk_nodes.txt:487` verified | applied |
| m-6 | How the model was established | `:18-24` | applied |

---

## Revision 5's new or changed decisions

| decision | finding |
|---|---|
| I-DM5, its dissents, alternative M | Interpretation grade is right; dissent text is false (A4-B1); M's argument is weak (m-7) |
| Run continuity on a write re-arm; run-end list | A4-C1 |
| Cyclic scan, cyclic inside test, saturated seam | Scan and inside test are sound; seam is ambiguous (A4-C2) |
| `am_bus_drive_attach` and the sense-bit entries; two-way checks | Right direction: no drive-field reads in chipset or memory, no chipset-field reads in the drive. `am_bus_reset` keeps wiring (`am_bus.c:371-377`); the machine reset calls `am_bus_reset`, not `am_bus_init` (`am_machine.c:151`). A4-C4, m-2, m-3 |
| `check_bus_discipline.sh` participant lists | Correct. `am_drive.c` calls no `am_bus_*` and no `am_cpu*`, so checks (2) and (3) will pass |
| Worst-field criterion | A4-B2 |
| Fallback shape and constraints | A4-C3 |
| C-DM14 | Sound; owner and trigger present (m-4) |
| Writes-quiet with no medium | Safe for R0463 today (no swap); m-5 |
| Decisions for Francesco | Decision 4 rests on A4-B1, Decision 6 on A4-B2, Decision 2's cost is incomplete (m-6). The rest are complete and explained |

**Other citations checked and correct:**
- AHRM: `ahrm_disk_nodes.txt:300-310, 312-322, 330-336, 433-435, 472-474, 486-493, 537-563, 579-589`.
- ADRs: `0052:184-190`; `0055:94-96, 119, 157, 347-348`; `0059:550, 553-563`; `0060:347, 355-362`.
- Code:
  - `am_chipset.c:3272-3273`;
  - `am_memory.c:591`, `am_memory.h:218`;
  - `am_bus.c:96-98, 355-362, 371`;
  - `am_machine.c:81, 462, 509-519, 524-540`.
- vAmiga: `DiskControllerEvents.cpp:18-26, 46-47`; `DiskController.cpp:343-346, 383-406`; `Agnus.cpp:138`.
- Counts: 14 `am_chipset_tick` test call sites in 6 C files.

---

## What is right and should survive

- **The drive as a machine component wired through the bus.** ADR-0023 D6 stays whole, the bus stays bookkeeping-only, and the field-by-entry DRESB reset table is sourced verbatim.
- **The controller/drive split.** A write completes whatever the drive does, the drive only stores or reads while selected, spinning and loaded, and there is no read call while writing. The primary floor and both emulators agree.
- **The sense lines crossing as a value.** The chipset reads no drive field and the drive reads no chipset field, and both directions are checked.
- **The participant-list additions, C-DM14, and I-DM5 recast as an interpretation** with a hardware trigger (only its evidence text needs fixing).
- **D1 (the medium), D2's track identity, and D5.3's structure:** cyclic scan, whole-sector application, C-DM7 and C-DM8.
- **The ESYNC step argument, C-DM11 and C-DM13, the I-DM1 weighing and the extended C-DK2.**
- **The D8 mapping, and the independent-vector and read-back plan.**

---

## Gate 3 model

**Opus**, per rule 13: a new machine component, a reset mapping and an MFM codec. If Francesco wants hardware-adjacent evidence on I-DM5 (Paula's serializer on an undriven read line), use `gate-deep-investigation` (Fable) for that one question.

---

**Final approval rests with Francesco.** For attempt 5: fix A4-B1 and A4-B2, apply A4-C1 to C4 and the minors, and tell R0464's parallel review about `0031:632-633`.

**Relevant paths:**
- `/home/francesco/projects/Aminds/docs/adr/0061-drive-and-medium.md`
- `/home/francesco/projects/Aminds/docs/adr/0031-disk-dma.md` (A1: `:491`, `:596-597`, `:632-633`)
- `/home/francesco/projects/Aminds/src/hal/rpi4/CMakeLists.txt` (`:199-200`, `:236-241`)
- `/home/francesco/projects/Aminds/src/hal/rpi4/main.c` (`:895-907`)
- `/home/francesco/projects/Aminds/tests/machine/test_disk_sense.c` (`:384`)
- `/home/francesco/projects/Aminds/releases/R0464_Disk_Controller_FIFO/docs/analysis/fifo_rule_sweep_rev5.c`
- `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/g2r462a4/rearm_gap.c`
- `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/r0462_g0/src/winuae_975a167c/disk.cpp` (`:1028`, `:4148-4179`, `:4209-4243`, `:4299-4315`, `:4636-4672`)
- `/tmp/claude-1000/-home-francesco-projects-Aminds/bb2d4b3e-4dd7-4fbc-bae5-1b9bacf30f9a/scratchpad/r0462_g0/arch/vAmiga_db1d4e5a4898cf9ec220d4c4620c87ae20a1384c/Core/Peripherals/Drive/FloppyDrive.cpp` (`:795-814`)
