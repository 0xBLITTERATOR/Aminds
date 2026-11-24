# R0570: blind Gate 2 review of ADR-0090 (draft 1), the spec draft and the Gate 0 research, attempt 1

- **Reviewer:** subagent `gate-architecture-review`, Opus 5.5 (claude-opus-5-5).
- **Input:** `r0570-gate0` at `e5b46df5` (`git archive` into `/home/francesco/aminds-build/r0570-review1/tree/`). The AHRM ADCD 2.1 corpus (`/home/francesco/ahrm_adcd21/txt/`) re-read at every cited line, every sha256 pin re-hashed. Nothing written to any repository; nothing built or run.
- **Record:** committed by the coordinating session from the reviewer's final message, 2026-11-24.

**Recommendation: BLOCKED.** Two blocking findings, nine conditions, eleven notes. Return to Gate 1 for B-1 and B-2, and apply C-1..C-9 in the same revision. A recommendation for Francesco's approval, not a gate pass.

The design is otherwise sound:
- The profile shape follows ADR-0020.
- The option is off by default.
- The merged compare keeps the per-colour-clock cost.
- The sense AND is graded as an inference.
- The convention for two selected drives is declared.
- The DF0 profile's identity can be proved.

## BLOCKING

**B-1. PBON's path to SEL3* has no design, and the precedent it cites has no route.**

Where the drafts cite it:
- `adr_0090_draft.txt:64`: "raises the drive pins event, as E-DT1 does for PB7".
- `specs/external_drives_machine.txt:54`: "by the same route E-DT1 uses for PB7".

The precedent has no route:
- ADR-0061 rows P5/P6 (`docs/adr/0061-drive-and-medium.md:1156-1157`) say "no hook, **and none needed**: PB7 is consumed only at a SEL0* falling edge … read live".
- The only callers of the pins event are `am_memory.c:755-757` (PRB/DDRB writes) and `am_machine.c:829` (RESET).

What is missing:
1. **PB6 moves on paths spec 5.5 does not list.** Spec 5.5 lists only the timer-A underflow. PB6 also moves on:
   - a CRA write that sets or clears PBON, or sets START. Starting the timer drives the toggle output high (`am_cia.c:601-608`, `:755`).
   - the fall of the one-E-period pulse (`am_cia.c:110-111`).
2. **Underflows happen in `am_cia_e_tick`, before the drive compare.**
   - The underflow runs in `am_cia_e_tick` inside `am_chipset_tick` (`am_bus.c:130`, `am_chipset.c:8268-8269`). The drive compare comes later, at `am_bus.c:176`.
   - `am_drive_pins_event` anchors at `now + 1`, on the premise that `enter_one_cck` has already completed for `now` (`am_drive.c:878-884`).
   - Raised at `now` with `next_boundary_cck == now`, the event gives `rot_hold = 255`, which breaks I-2, and skips the due boundary.
3. **The chipset and the CIA cannot call the bus.**
   - `check_bus_discipline.sh` and ADR-0061 D3.6 forbid it.
   - So the bus would have to poll on every colour clock. That contradicts D4.7's "ONE LOAD AND ONE COMPARE".
4. **ADR-0022 Amendment A1 is not addressed.**
   - A1 is RATIFIED, and R0561 (held) evaluates timer A lazily (`0022:494`, `:562`).
   - The Release Document's "Gate 3 re-checks" (`:56`) treats this as an integration check. It is a design dependency.

Fix, at Gate 1:
- **(a) Specify the route:**
  - its origin, with ADR-0022 annotated;
  - where the bus consumes it;
  - the anchor arithmetic for an event raised inside the tick;
  - the cost with DF3 unattached (it must be zero) and with DF3 attached;
  - the closure table rewritten as P7a CRA write, P7b TAHI/one-shot start, P7c underflow, P7d pulse fall, with the field set of `check_drive_event_closure.sh` extended;
  - the R0561 rebase obligation.
- **(b) Or declare a convention with a trigger:**
  - DF3's work gate reads SEL3* live at its own boundaries;
  - a motor latch on a PBON-driven SEL3* edge is not modelled;
  - the trigger is software that drives SEL3* with PBON.

Either way it is an architectural choice with a cost in the hot loop. It goes to Francesco (C-9): his R6 a accepted that "PBON's path … needed", not a particular route.

**B-2. The identification citation and the ID source conflict.**

The citation does not carry the claim:
- `adr_0090_draft.txt:26` cites node01AB for "$FFFF FFFF after inversion … an absent port reads its pull-ups, 'no drive present'".
- node01AB carries neither clause. Its table reads "Reserved ($0000 0000)" (`node01AB.txt:51`), and it states no inversion.

SRC-DK1 is not named:
- node01AB is the dissenting source of ADR-0055's **SRC-DK1** (`0055:384`).
- ADR-0090 never names SRC-DK1, which breaks protocol rule B-iv.
- SRC-DK1 had "no model impact" only while no external drive existed. D4.3 now makes it load-bearing.

A grade is wrong:
- D4.3 (`:61`) and spec 4.3 (`:44`) grade "RDY* low whenever the motor latch is off" as [SRC].
- It is a reading of the all-ones ID, so it is [INF].

Fix:
- Cite node01AB only for the 32-iteration sequence (`:20-32`).
- State SRC-DK1 and how rule B-ii resolves it:
  - node0111 alone states the inversion (`:38-39`);
  - RKRM `disk.h` gives the raw bits, at V37 grade;
  - node01AB, read literally, decodes an absent port as "Amiga standard";
  - [MODEL]: Kickstart 1.3 mounts the drive.
- Add SRC-DK1's new status to ADR-0055 A2's rows.
- Regrade the motor-off rule as [INF].

## CONDITIONS

- **C-1. Route the two-selected decision through the bus.**
  - Problem: spec 7.2 has the drive call `am_bus_drive_lower_serving`. But `am_drive.c` calls no `am_bus_*` function (`check_bus_discipline.sh`; ADR-0061 D4.4), and the drive holds no bus pointer.
  - Fix:
    - the bus decides in its dispatch (spec 6.1) and passes a deliver/suppress flag, or calls a second entry;
    - the bus increments `twosel`;
    - remove the [DECIDE-G3];
    - state whether the write-branch boundary of a suppressed unit counts.
- **C-2. Hash coverage of the external drives.**
  - Problems:
    - Spec 8.2 omits `chng`, `prev_pins`, `rot_hold`, `word`, `wspan_first/len/last` and `recording`, which DF0 hashes (`am_machine.c:1416-1418`).
    - `check_hash_coverage.sh` (1) matches by name, so it cannot see the omission.
    - The line attaches only the unit-less taps (`am_machine.c:1152-1153`), so the sector writes of DF1-DF3 never reach the hash (ADR-0063 D2(e)).
    - Spec 8.3's "bits 63-62 of the folded 64-bit value" does not exist: the fold is two 16-bit FNV inputs (`:1117-1118`).
  - Fix:
    - the external fold is exactly DF0's group-0 word plus its group-5 list;
    - under XD, the unit taps carry both the track and the medium streams, with the unit folded first for units 1-3;
    - entries for `ext`, `drv_next`, `twosel`, `sel_pin`, `external` and the machine's `ext`;
    - `check_hash_coverage.sh` (4) amended;
    - a per-member perturbation test on `ext[0]`.
- **C-3. A stale merged word must fail loudly.**
  - Problem: if `drv_next` is greater than a unit's `next_boundary_cck`, that unit is never served again, and the guard at `am_drive.c:936` is never reached. ADR-0061's I-4 forbids this (`am_bus.c:163-166`).
  - Fix:
    - state the invariant that `drv_next` is the minimum over the attached units;
    - every match and every recompute refuses an attached unit with `next_boundary_cck < cck`;
    - mutants that drop the recompute after a pins event, after insert and after DRESB.
- **C-4. Identity acceptance 12.1 cannot pass as written.**
  - Problem: the host defaults to Debug (`CMakeLists.txt:12-13`). The new `#ifdef` lines shift the DWARF line numbers and the `cpp -E` markers, so the objects and the preprocessed text both differ.
  - Fix:
    - cmp the board images (`objcopy -O binary`; `src/machine` uses no `__LINE__`/`__FILE__`);
    - on the host, compare objects after `--strip-debug`, or `-P` text normalised;
    - add the stripped `refexport` and `refexport_new` binaries.
- **C-5. The exporter's `--profile` is already taken.**
  - Problem: R0512 uses it for per-field host time (`refexport_main.c:12`, `:30`; `refexport.h:56`; `refexport.c:592`). Spec 10.1's "refuse any other value" is false today.
  - Fix:
    - a new option name, only in `refexport_xd`;
    - `refexport_main.c` added to the scope;
    - per-unit medium buffers specified (the state holds two, `refexport.c:275`).
- **C-6. The drafts disagree about `src/hal/`.**
  - Problem: the ADR's Scope (`:22`), D9 (`:93`) and the Release Document (`:55`) say "no src/hal/". D3.4 (`:55`), spec 1.3 (`:21`) and spec 11 (`:93`) add `AMINDS_EXT_DRIVES` to `src/hal/rpi4/CMakeLists.txt`.
  - Fix: either name that one file everywhere and amend the Native USB dependency line, or build 12.8's image with a documented configure-time `-D`.
- **C-7. Amends and §7.5 alternatives.**
  - Problem: D4.4 moves select-application from the chipset (`am_chipset.c:3638-3643`; ADR-0055 D2 row SEL0* = 1 and D3; ADR-0022 D2) into the bus.
  - Fix:
    - name ADR-0055 D2 row 2, D3, SRC-DK1 and ADR-0022 in the amends table;
    - record the alternatives: where the sense is composed, where the hash goes, the PBON route, and where the suppression lives.
- **C-8. Pass conditions for 12.6 and D1.3(b).**
  - The pass facts to list:
    - one ID burst per external line;
    - a unit that does not answer is never selected again, and its run is barrier-identical to the profile without it;
    - a unit that answers is mounted and polled;
    - with a medium, CHNG* is cleared and track reads are above 0.
  - Also:
    - the figures are recorded, not asserted;
    - name the DF1 medium (in the 2026-11-16 run, Eon B);
    - nothing is written to a card or to a committed file.
- **C-9. Questions for Francesco.** "None open" (`adr:146`) is no longer true: B-1's choice goes to him, neutrally, with its reasons and costs.

## NOTES

- **N-1.** The sweep command is plain `grep`, not A-iv-bis's `LC_ALL=C /bin/grep -a`. Re-run, it gives the same lists.
  - The P1 mechanisms PBON, identification, daisy chain, DRESB and INDEX have no disposition table.
  - State that they rest on the sweeps of ADR-0055 and ADR-0061, or add the tables.
- **N-2.** `gate0_research.md:85` says "all three selects reach DB23" as fact. node00FB says "Not all select lines may be implemented" (`:35`). Grade it [INF] and quote the caveat.
- **N-3.** `adr:26` cites node01AA without RDY- (`:33-35`) and CHNG- (`:89`). "Only" is ADR-0055 D2's ratified reading; say so.
- **N-4.** Context 5's host timings are graded [MODEL]. They are wall-time measurements of a scratch build, and +0.3 % lies within the base runs' own spread (`experiment_results.txt:119-122`).
- **N-5.** Spec 4.1 cites `am_drive.h:236-246` for `trk_len`; the field is at `:240-249`.
- **N-6.** Spec 3.2 sets `sel_pin` to $08 on unattached units. Set it per unit, or to 0.
- **N-7.** Saturate `twosel`, as `bad_sectors` is saturated (`am_drive.c:465`).
- **N-8.** `am_machine_drive_light` has no consumer in P1. Defer it to P3, or test it.
- **N-9.** 12.8 is an obligation, not a test. 12.9's hunk check is release-local; it is retired at the freeze.
- **N-10.** Rule 13's heading says Gates 2-4, but its bullets name only Gates 2 and 3. Record the reading behind running Gate 4 on Sonnet.
- **N-11.** M4 b's cost, "a stream no software can use", is an unflagged inference.

## Checks that passed

- **Manifest.** §2.3 :433, §2.3.1 :437, §2.4 :445-458, §4.3 :696, §4.4 :729-738, §15.2 :1728-1750, §15.3 :1754-1768 and §17.8 :2062/:2071 all carry their claims. G1 a needs no Manifest text.
- **AHRM pins.** Every sha256 pin matches. These quotes are verbatim at their lines:
  - node018F :48-59; node01AA :27/41/47/71/76-84;
  - node0111 :17-39; node0135 :18-19; node0110 :65-67;
  - node0112 :19/:24; node0003 :37; node012E :57;
  - node0114 :23/:35; node0192 :26-27/:39-45;
  - node0193 :35-40; node0117 :26; node00EE :46.
- **Code anchors.** Every anchor is at its line except N-5's. `am_drive.c` and `am_drive.h` have had no commit since `47e73207`. The 2026-11-16 figures match `experiment_results.txt`. The 2,615 µs margin equals 5,000 − 2,385.
- **ADR-0020.** The profile is a const descriptor, with four PAL objects.
- **D5.3.** It is sound: `am_chipset_disk_output` is a const query.
- **The DF0 profile is unchanged.**
  - The pins mask is $8F.
  - The bus-composed sense equals `am_chipset.c:3668`.
  - The merged word with DF0 alone equals DF0's `next_boundary_cck`.
  - Rows 12.2-12.4 follow §4.4.
- **His answers bind the drafts.** M1 b, M3 a, M4 a and G1 a are applied. Nothing from P2 or P3 is in the scope.
- **Opus at Gates 2-3 is warranted** under rule 13.
- **Questions.** G1, M1, M3 and M4 are put neutrally.

## Not verified

- The 2026-11-16 host figures and the patch's dry run (not re-run).
- The RKRM V37 files outside the repository.
- What Kickstart 1.3 does with two drives selected.
- The cost on the board.
- Whether any ROM path sets CIA-B CRA PBON.
- ADR-0071 and ADR-0059 beyond what P1 touches.
