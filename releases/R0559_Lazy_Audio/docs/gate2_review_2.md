# R0559 Gate 2: Architecture Review, attempt 2 (blind)

**Reviewed:** branch `r0559-gate0`, head `c41600d0`, worktree `/home/francesco/aminds-build/r0559-wt`, read only. The base for every code citation is `main` `8259b2d8` (`git diff --stat 8259b2d8 HEAD -- src include reference tests tools` is empty). The documents reviewed are `releases/R0559_Lazy_Audio/docs/adr_0041_a1_draft.md` (draft revision 2), `releases/R0559_Lazy_Audio/R0559_Lazy_Audio.md`, `docs/research/r0559_lazy_audio/gate0_findings.md` with its `evidence/` (prototypes E and E2, the harness `tools/audio_diff.c`, `mutants_e2.txt`, `oracle_E2.txt`, `ab_lto.txt`, `cia_remeasure.txt`), and `releases/R0559_Lazy_Audio/docs/domande_ratifica.md`. I checked attempt 1 (`gate2_review_1.md`) and the author's answer (`gate2_response_1.md`) against the text and the test plan, not against the answer's own summary.

**Model.** `gate-architecture-review` subagent, served as Claude Opus 5.5. The user-level `~/.claude/settings.json` sets `effortLevel: high` for that model. The project's `.claude/settings.json` carries no model pin. The Machine Timing override does not apply (that phase closed on 2026-08-24). No fallback was observed.

**Authority.** This is a recommendation to Francesco. It does not pass the release past Gate 2.

**Method.** I read the source at the base, the two prototype diffs and the harness, and re-ran the AHRM sweep (`LC_ALL=C grep -a -l -i`). I built nothing: both blocking findings below are shown by reading, and neither needs a run to be seen.

---

## 1. Verdict

**BLOCKED.** There are two blocking findings (R2-B1, R2-B2). Both are text and test-plan changes, and each is small:

- **R2-B1.** Invariant 1 as restated is false for the correct design at reset (O6). The "0 violations" evidence measured a weaker property.
- **R2-B2.** A §6.4 defect in the research record. "At least 124 colour clocks (node0016)" remains in the findings, although the response says it was corrected there.

The mechanism is exact by construction on every path I traced. Attempt 1's B1 is resolved. B3 is resolved in design, with gaps (C1-C6). B2 is resolved for invariant 2 but not for invariant 1. A third attempt can be a delta check of R2-B1, R2-B2 and the "fix before ratification" C items (C1-C4, C7, C14).

---

## 2. Attempt 1's blocks: resolved in the text, or only answered?

### B1 (M3 not equivalent; harness blind between a write and the next tick): RESOLVED

| Required by attempt 1 | Where it now stands |
|---|---|
| 1. Withdraw M3's equivalence in all four documents, keep M9's | Withdrawn in all four: the draft (`adr_0041_a1_draft.md:121`, `:130`), the findings (`gate0_findings.md:14`, `:250`), the Release Document (`R0559_Lazy_Audio.md:66`) and the questions (`domande_ratifica.md:9`). M9 is kept with attempt 1's reason (draft `:81`, `:130`; findings `:253`). |
| 2. T2 observes after every write as well as after every tick; M3 and M13 caught by T2 | **In the test plan:** draft `:129` ("It observes the exact state after every tick AND immediately after every register write"). **In the harness:** `evidence/tools/audio_diff.c:51` (`observe()` inside `wr()`) and `:115`. **Measured:** M3 is caught at trace line 67 and M13 at line 66 (`evidence/mutants_e2.txt`). |
| 3. A machine-level Copper case, if it can be built deterministically | Conditional, in T2 (draft `:129`). Attempt 1 asked for it conditionally. The chip-level harness already covers the window, so this is acceptable. |
| 4. Name the in-clock engine-order coupling (§16.3) | D7.5 (draft `:121`) and findings §10 item 6 (`:298`). The code has a precedent for the same window, which D7.5 could cite: R0530's INTREQ re-set (`am_chipset.c` after `:2471`: "the Copper runs AFTER that block"). |
| 5. Keep D6's ordering clauses as the second line | D6 (b)2 (draft `:101`) and T4 (f) (`:113`). |

One residue, non-blocking (C8). The response (`gate2_response_1.md:9`) says M3 and M13 "are caught by the harness ... and by the per-line hash". Its own evidence says the opposite: both read "hash PASS" on all three titles (`mutants_e2.txt`, rows M3 and M13). The findings (`:251`) say this correctly.

### B2 (false invariants): PARTLY RESOLVED

- **Invariant 2' is now true for the design** (draft `:43`).
  - After an evaluated clock, `left = min - 1`, so every exact counter is at least `left + 1`.
  - A skipped clock lowers both sides by one.
  - A write sets both fields to 0, which makes the clause vacuous.
  - The harness checks it as stated after every write and every tick (`audio_diff.c:43`).
- **Invariant 1 is still false for the design** at O6. This is R2-B1.
- **Invariant 3** is true. It is ADR-0041's own invariant, and its premise writer is not pinned (C16).

### B3 (D6 cannot hold the set closed): RESOLVED IN DESIGN, WITH GAPS

Each part attempt 1 required is now in D6:
- the readers' callers are pinned by function and count ((b)1);
- the payment sites are pinned by count, with an ordering clause ((b)2);
- the writers of `aud_quiet`, `aud_state`, the stored counter, the two new fields and `dmacon` are pinned ((c)3-5);
- a whole-representation clause exists ((d));
- D6 is retitled, and its blind spots are named (`:111`);
- the check has its own mutants (T4 (a)-(k)).

The design is sound. Six details would make the script either fail on the correct code or miss what it says it finds:
- the O5/(a) contradiction (C1);
- the operand filter of (d), which misses today's instance (C2);
- a wrong function count (C3);
- the header declaration, and `tests/` (C4);
- the order inside `aud_tick` (C5);
- the "four calls" form (C6).

These are not blocking: none changes the design, and each is one sentence. C1-C4 must be fixed before ratification, because each makes the ratified D6 text disagree with a correct Gate 3 script.

---

## 3. What is genuinely new

This is the same as attempt 1, and Gate 0's escalation is accepted as given. It is the first state in the bus process's per-colour-clock engines whose **stored value is not the model's value** between observations:
- for a non-quiet channel, the exact counter is `aud_percnt_stored[x] - aud_lazy_debt`;
- it is read through a non-mutating accessor at a closed set of observation points.

ADR-0041 (R0432) and R0481 skip no-ops or pure reads. ADR-0061 A1 schedules a boundary whose fields do not drift. Revision 2 adds a second new element: **an observer that computes a value the representation does not hold** (O4, O5). This is better than revision 1's mutating barrier:
- the H and W hash images run the F image's representation;
- §15.6 is cleaner, because no `am_machine.c` code mutates chipset state to observe it.

A1.5 sets the precedent the lazy CIA will cite.

## 4. Priority order and boundaries (Manifest v2.2 §4.4, §7.3; §14-§16)

- **Scanline determinism**, above the order, holds: nothing reads a clock or thread state, and the debt counts calls (D7.1).
- **Historical fidelity** is untouched. No arc, request, interrupt, sample or slot claim moves, and `reference/` is unchanged.
- **Architectural correctness** holds by construction (§5.1 below). The apparatus has the gaps R2-B1 and C1-C6.
- **Performance:** host core 0 is 8.8 % lower on *Spooky Town*. The board figure is an estimate (§5.10).
- **Maintainability** is the cost: an observation table, three invariants and a four-level check. The cost is proportionate, and A1.5 makes it reusable.
- **§14.2 and §14.3:** all the mechanism stays in `src/machine`. The one new public surface is a `const` accessor, and the tap (`am_chipset.c:7653`) is unchanged.
- **§15.6:** improved by the non-mutating barrier (D4, D7.6).
- **§16.2:** no audio field is read by Denise, Paula, presentation or the HAL. I re-grepped: outside `am_chipset.c`, `am_machine.c:1276` and `tools/research/run_guest_hash.c:61-69`, nothing names an `aud_` field.
- **§16.3:** D7.5 names the engine-order coupling, and D7.1 names the calls-per-clock coupling.

The reading of §17.3 is Francesco's ratified R0552 Q1: a release may change how the bus process computes, provided every observation is exact. I checked the quotations: `Aminds_Development_Manifest_v2.2.md:738`, `:1976-1980`.

---

## 5. Independent review

### 5.1 Exactness by construction

I traced the design against `aud_tick` at `am_chipset.c:5763-5820` and found it exact.

- **What a skipped clock leaves out.** A skipped clock has `left != 0` and an hpos outside `$0D..$13`. Every non-quiet channel is then in 010/011, and its exact counter is at least `left + 1`, which is at least 2. So the base would take R0481's fast path for every channel (`:5810-5815`), and would not run `aud_service`, because that runs only at `hpos == $0D + 2x` (`:5797`).
- **What the base does on that clock** is one decrement per non-quiet channel, nothing else. The skip records exactly that as one unit of debt.
- **On the arc clock** `left` is 0. The tick pays, the counter is exactly 1, and `aud_arc` sees `perfin` at the Reference's clock.
- **Counter 0** is excluded, and **counter 1** gives `left = 0`.
- **The window.** Inside the window every clock is evaluated, so `dma_slot_taken` (`:5402`), which the Blitter reads, is the Reference's.
- **The all-quiet early return** (`:5768`) precedes the skip test. It is sound because `aud_quiet == 0x0F` implies `debt = left = 0`: a bit is set only on an evaluated clock, after the payment, and the horizon is 0 when no non-quiet channel remains (D3, draft `:56`).

### 5.2 The observation points: a closed set

**No path sees an unpaid debt.** Every reader and every writer of a premise, at the base:

| Kind | Site | Why it is safe |
|---|---|---|
| Readers of the stored counter | `aud_arc` `:5436` (`perfin`) | evaluated clocks only, after O1 |
| | fast path `:5812` | evaluated clocks only, after O1 |
| | `aud_requiet` `:5697` | evaluated clocks only, after O1 |
| | `aud_dat_write_event` `:5329` | write path, after O2's payment at the top of the AUDx block |
| | the hash `am_machine.c:1276` | becomes accessor reads (O4) |
| | `tools/research/run_guest_hash.c:61` | moves to O7 |
| | the suites (`tests/machine/test_audio_quiescence.c`, 20 hits; `test_audio_dma.c`, 9) | move to O7 |
| Writers of `aud_quiet` | `:322` (init), `:700` (reset) | O6 |
| | `:1844` (AUDx block, before its inner switch, so before the `aud_dat_write_event` call at `:1916`) | O2 pays first |
| | `:2471` (DMACON clause) | O3 pays first |
| | `:5698`, `:5700` (`aud_requiet`) | evaluated clocks only |
| Writers of `aud_state` | `:658-661` (reset) | O6 |
| | `:5331` (the write path) | in the state-000 branch, so the channel is quiet or the debt is 0, by invariant 2' |
| | the arcs `:5450-5665` | evaluated clocks only |
| Writes into the chipset | the CPU via `am_memory.c:843`; the Copper via `:4443`; the audio DMA and attach deliveries via `aud_deliver` `:5217` | all reach `am_chipset_custom_write` (`:1338`) and nothing else |
| Interrupts, requests, slots | raised in arcs or in the write path; `aud_service` only in the window | the arc clock and the window are always evaluated |
| The tap | `am_bus.c:294`, every 64th colour clock | reads `aud_outsample` and `aud_vol`, which change in arcs and writes |
| The barrier | `am_machine_line_barriers` `am_machine.c:1419-1458` → `line_barrier` `:1232` | reads through the accessor (E2). It may follow a Copper write made after the clock's audio evaluation; the accessor is exact there because O2/O3 pay before changing the non-quiet set |
| Reset paths | `machine_reset` (`am_machine.c:212` rewinds the timing; `:219` resets the chipset); the RESET instruction `:682`; /KBRST via `src/hal/am_input_port.c` → `am_machine_reset` | O6 |
| Clock delivery | the debt counts calls; `am_chipset_tick` has one caller (`am_bus.c:130`), and `aud_tick` one call site (`:7994`); the overflow return (`am_bus.c:133`) comes after the tick | base and lazy count a failed clock alike |

### 5.3 The structural check: can it hold the set closed, and does it say what it cannot see?

Its idiom (comment-stripped text, a loud failure on an empty strip, counts stated as numbers, its own mutants) matches `check_hash_coverage.sh:46-58` and is sound.

The blind-spot list (draft `:111`) names:
- aliasing through a pointer;
- hidden calls;
- `void *` spellings;
- writers that are not C.

It should also name, or close:
- **the operand-name filter of (d)** (C2);
- **the order of reads inside an allowed function** (C5);
- **reads from `tests/`** (C4).

### 5.4 The restated invariants

Invariant 2' and invariant 3 are true for the correct design. **Invariant 1 is not** (R2-B1).

### 5.5 Debt and horizon arithmetic across reset, /KBRST, DMACON, AUDx writes and the cores schedule

All of it is correct for the design.

- **Reset and /KBRST:** both fields are zeroed (O6) and `aud_quiet = 0x0F`.
- **DMACON and AUDx writes** pay, then clear `left`, then change the mask. The order is pinned by (b)2.
- **A Copper write after a skipped `aud_tick` in the same clock.** The payment subtracts a debt that includes that clock's own skip. That gives the base's post-clock counter, and the next clock is evaluated.
- **The cores schedule:** the chipset is ticked only on core 0, and `line_barrier` runs on the bus thread. No cross-core read of audio state exists.
- **Bounds:**
  - `left` is at most 65,534 (counter 65,535 minus 1).
  - So the debt between payments is at most 65,534, and at most 226 on a real clock, because the window forces an evaluation every line.
  - The 16-bit modular payment is exact.
  - The bound is not stated (C13).

### 5.6 The non-mutating barrier and the hash-coverage classification

E2 hashes four accessor values in the stored array's place, so the group-3 bytes are identical. It measured the barrier stream with groups equal to the unchanged machine's on all four titles, 5,772,000 barriers on *Spooky Town* (`evidence/oracle_E2.txt`).

The classification follows `check_hash_coverage.sh` (1) ("never both, never neither"):
- `aud_lazy_debt` and `aud_lazy_left` are excluded with a reason;
- `aud_percnt_stored` is excluded, with the reason "hashed through the accessor";
- the counter is held by a separate accessor clause.

That is correct. The script recognises only `LH(ptr->member)` forms (`:150-163`), so a hash of a local array is invisible to coverage (1), and the new clause is necessary. Its stated form is off (C6).

### 5.7 The mutants, and the one equivalence claim (M9)

- **The table is reproducible from `mutants_e2.txt`, and the counts in the questions match it.** Of the 15 mutants run, the harness catches 13. M8 is caught only by the per-line hash. M3, M4, M10 and M13 are missed by every title.
- **M9 is equivalent. I re-derived it.**
  - After `am_chipset_reset`, `aud_quiet` is `0x0F` (`:700`).
  - The only way out of all-quiet is O2 or O3. The `aud_requiet` clear (`:5700`) runs only inside the loop, which the early return bars.
  - O2 and O3 pay while every channel is still quiet, so the stale debt is subtracted from nobody, and they set `left = 0`.
  - The accessor ignores the debt of a quiet channel.
  - O5 and the hash exclude the two fields.
  - It is held structurally by (c)4, because reset is one of the listed writers of both fields.
- **The ratifiable text misstates what catches M3, M4 and M13.** It says the harness is the only catcher (draft `:130`; domande `:16`). The structural check also catches all three by their form:
  - (b)2's count of three payment sites, and T4 (e), catch M4;
  - (b)2 and T4 (f) catch M3 and M13.

  Only M10 is caught by the harness alone (C9).

### 5.8 No Magic

- **Constants:**
  - the window bound `AM_CHIPSET_AUD_SLOT0 + 2 x (4 - 1)` (`am_chipset.h:1228`, `$0D + 2x`): spelled from constants;
  - `0x0F` (four channels): ADR-0041's own;
  - counter 1 (node00F2's `perfin`, "value = 1"): sourced;
  - counter 0 (the F-17 wrap): sourced;
  - 227 (the PAL line): standard;
  - 64 (`AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK`): an existing constant;
  - rule L's 5 ms: Francesco's choice, recorded as his.
- **Unexplained:**
  - the `uint32_t` width of the two fields, with no bound stated;
  - T2's "one per 3 to one per 10,000" density (draft `:129`); the Gate 0 harness used 1 to 2,048 (C13).

### 5.9 Citations (§6.4)

| Citation | Checked against | Result |
|---|---|---|
| node00F2: "clocked at the clock constant rate"; "counts down to one ... reloaded at these transitions"; "about 14 clock cycles later"; `percount`, `perfin`, `percntrld` | `node00F2.txt:19,28-30,48,92,96,98` | Carried |
| nodes 0013-0017: write-only | the `W` column of each node | Carried |
| node0016: "minimum 124" as **advice** (draft `:16`) | node0016 ("should be placed") | Carried |
| node0016: "**at least 124 colour clocks**" as a property of the model's channel (findings `:36`) | node0016; `am_chipset.c:1866-1872` | **Not carried: R2-B2** |
| The Family A sweep | re-run | Reproduced (`period counter`, `perfin` and `AUDxIR` in 00F2 only; `length counter` in 00E4 and 00F2; `AUDxPER` in the eight listed nodes) |
| Figure 5-8 | not re-opened, marked so (findings `:70`) | Accepted, as at attempt 1: no arc changes, and the claim is exactness against the Reference, which carries the same arc table |
| ADR-0041 D4 "at every instant ... identical state" | `0041-audio-quiescence-gate.md:202-203` | Carried |
| ADR-0041 D2 "`aud_arc` being called from nowhere else" | `:126-127` | Carried |
| ADR-0029 D1 `aud_percnt` u16 | `0029-audio-dma.md:64` | Carried |
| R0481 "nothing is deferred ... needed an amendment with its own Gate 2" | `R0481_Audio_Countdown_Fast_Path.md:43-47` | Carried |
| Manifest v2.2 §4.4 and §17.3 | `:738`, `:1976`, `:1977`, `:1980` | Carried |
| R0558 S1: 100,088; 96,969-97,446; 151-156 k instructions; IPC 1.53-1.58 | `reading_row1.md:14,16` | Carried |
| R0558 audio 79-101 ms of 565-695 ms | `r0558_core0/gate0_findings.md:15,56` | Carried |
| R0460's 6.9 % from one flag | `R0460 ...:37` ("6.90 %") | Carried |
| Cortex-A72 "up to three a cycle" as the **dispatch** width (draft `:144`; findings `:265`) | `a72_trm_r0p3_fetch_unit.txt:10-11`: the fetch unit "delivers up to three instructions per cycle to the instruction decode unit" | The number and its use (a front-end ceiling of 3 instructions a cycle) are carried; the word "dispatch" is not. C12 |

### 5.10 The board estimate, and the CIA-against-audio comparison

**The board estimate** is honestly labelled. "Not a floor" is said in three places. The `-flto` A/B is reported as a host fact only (findings `:179`), and t = 120 is excluded. Only C12's wording remains.

**The CIA-against-audio comparison is less firm than the questions present it (C10).**

The core-0 figures (audio -8.8 %, CIA -7.7 %; forest -8.3 against -5.4; credits -6.4 against -8.2) come from **two single runs with different baselines**. The unchanged machine itself reads differently in the two runs:

| Stretch | `lp_spooky_summary.txt` | `cia_remeasure.txt` | Difference |
|---|---:|---:|---:|
| All | 8,547 | 8,464 ns a line | 1.0 % |
| Forest | 9,456 | 9,240 | 2.3 % |

So the 1.1-point margin is within this instrument's run-to-run spread. The forest's 2.9 points sit on a 2.3 % difference between bases.

The interleaved A/B, which has three repetitions and an sd of at most 0.3 %, gives the same direction (audio -5.5 %, CIA -4.6 %). It also shows the CIA ahead on *State of the Art* (-4.9 against -3.9) and on *Workbench 1.3* (-9.3 against -1.1).

The paragraph is honest in intent. It should name the instrument's spread and lead with the A/B.

### 5.11 The questions: real decisions?

- **Q2 and Q3** are real decisions.
- **Q1 is real, and its option (b) is correctly costed as an edit of the draft's binding T2.** But its cost sentence overstates M4 (C9).
- **Q3** still quotes R0558's audio -11.2 % and both together -19.3 % (domande `:32`), right after the honest paragraph says the shipping form reads -8.8 % (C10).
- **Q2 should say what is not offered:** a board Oracle on a kernel whose bus code changes and is compiled by `aarch64-none-elf-gcc -flto` (C11).

---

## 6. Blocking findings

### R2-B1: invariant 1 is false for the design at O6, and its "0 violations" evidence is for a weaker property

**The claim.** Draft `:42`: *"Payments happen only at O1, O2 and O3 ..., and between two payments `debt + left` is constant."* Draft `:41` says the invariants are "asserted by the new suite after every colour clock and after every write of every scenario; checked on the Gate 0 prototype ... with **0 violations**". The same claim is repeated at findings `:14`, `:221` and `:254`, at domande `:13` ("le tre invarianti del progetto reggono"), and at `gate2_response_1.md:10` ("the original sum is in fact true").

**The counterexample.**
1. O6 is reset or init: `am_chipset_reset` zeroes both fields (`evidence/prototype_E.diff`, hunk at `am_chipset.c:701`). O6 is not one of O1-O3, and it is not a payment (D4, draft `:66-68`, defines payment as O1-O3 only).
2. A RESET instruction while four channels play, mid-horizon, therefore takes `(debt, left)` from `(d, l)`, with `d + l > 0`, to `(0, 0)`, with no payment in between.
3. T2 binds exactly this scenario: "the RESET instruction's chipset reset mid-run" (draft `:129`). So a Gate 3 suite that asserts invariant 1 as written will fail on the correct implementation, and Gate 3 cannot correct ratified text. This is attempt 1's B2 standard.

**Why the evidence did not see it.** The harness does not check the stated property:
- Its invariant-1 test is `if (have_prev && debt == prev_debt + 1 && sum != prev_sum)` (`audio_diff.c:118`). That says "a skipped clock conserves the sum", which is a different and weaker statement.
- It never observes between a reset and the next tick (`:112` resets; the next `observe()` is after the tick at `:115`).
- The write rule is checked separately (`:54`).

**Required.**
1. Restate invariant 1 as a property the design has. For example: *"Every skipped colour clock moves exactly one from `left` to `debt`. The only other changes to either field are O1 (pays, so `debt = 0`, and sets `left`), O2 and O3 (pay, and set `left = 0`) and O6 (sets both to 0). Hence, between two consecutive events among O1, O2, O3 and O6, `debt + left` is constant."*
2. Bind T2 to check it **as stated**:
   - track the sum from the last of those events, and assert it at every observation;
   - observe immediately after each reset as well as after each write and tick.
3. Correct the evidence sentences: say what the Gate 0 harness checked, or re-run it with the stated check.
4. A1.5 (draft `:171`) makes "each invariant checked after every tick and every write" reusable for the CIA. Add "and after every reset" there.

### R2-B2: §6.4, a citation that does not carry its claim remains in the research record

**The claim.** Findings `:36`: *"A channel in 010/011 therefore changes state once per period, **at least 124 colour clocks (node0016)**, and in between only the counter moves."*

**Why the citation does not carry it.**
- node0016 gives advice: "the smallest number that **should** be placed in this register is 124".
- The model stores and runs any period. Its own comment, citing the same node, says the minimum "is advice about sound quality, not a hardware clamp" (`am_chipset.c:1866-1872`).
- The harness drives periods 0-5 (`audio_diff.c`, `perset == 1`).
- As a property of the model's channel, the sentence is false, and the cited node does not say it.

**It was flagged and declared fixed.** Attempt 1 raised this as C7. The response (`gate2_response_1.md:23`) says "A1.1 and the findings: 124 is node0016's advice". The draft was corrected (`:16`); the findings were not.

**Required.**
1. Restate findings `:36` as the draft's `:16` does: 124 is node0016's advice, and the model and the design are correct for every period, 0 and 1 included.
2. Non-blocking part: when Gate 3 annotates R0481's comment (D9; `am_chipset.c:5800-5801` carries the same "at least 124 colour clocks"), carry the same correction.

---

## 7. Non-blocking changes

**Fix before ratification** (each makes ratified text disagree with a correct Gate 3): C1, C2, C3, C4, C7, C14.

- **C1: O5 contradicts D6 (a).**
  - D5 O5 (draft `:80`) skips `aud_percnt_stored`'s bytes. D6 (a) (`:97`) says the field is named "not in `am_chipset_state_equal` (O5 skips its bytes)".
  - `am_chipset_state_equal` is in `am_machine.c:1578`. Skipping a member's bytes needs `offsetof` and `sizeof` of it, which names it, unless the bytes are reached through neighbouring members' offsets. That is fragile, and the check would not see it.
  - Choose and state one: (a) admits `offsetof(`/`sizeof(` operands in O5, counted; or O5's skip is a helper in `am_chipset.c`, listed in (a).
- **C2: D6 (d)'s operand filter misses today's instance, and one kind of comparison is not conservative.**
  - **The filter.** The operand list (`am_chipset_t`, `am_machine_t`, `chipset`, `m->chipset`, `*m`, `*machine`; draft `:108`) does not match the one whole-chipset comparison in `src/`: `memcmp(a, b, off)` and `sizeof(*a)` (`am_machine.c:1583-1584`). Nor does it match the exporter's spelling `s->m` (`tools/refexport/refexport.c:528`). So "a new hit fails the check" is overclaimed.
  - **The fix:** grep every `memcmp`, `memcpy`, `fwrite` and whole-object `sizeof` in `src/`, `src/hal` and `tools/` unfiltered, and disposition each (the list is short), or filter by declared type. Add a T4 mutant that uses an unlisted name.
  - **Which comparisons can mislead.** Placing the two fields at the struct's end (D2) has a consequence. Prefix comparisons up to `offsetof(am_chipset_t, clxdat)` (`tests/machine/test_timing_master_clock.c:921`) cover `aud_percnt_stored` but not the debt. Those are the only comparisons that can report "equal" for different exact states:
    - a whole-struct memcmp is conservative: it includes the debt, so it can only report false inequality;
    - a prefix memcmp is not.
  - Their disposition must say "identical call histories, hence identical debts", or the comparison must move to O5.
- **C3: wrong count in (c)3.** "Six assignments in five functions" (draft `:104`) is wrong:
  - `:1844` and `:2471` are both in `am_chipset_custom_write` (`:1338` to `:2533`);
  - so the six assignments are at five sites in **four** functions: init `:322`, reset `:700`, `am_chipset_custom_write`, and `aud_requiet` `:5698`/`:5700`.
  - Likewise (b)2's "three times" is three sites in two functions.
  - A script attributing by function, as (a) says it will, would state 4.
- **C4: the header, `tests/`, and the prototype's split.**
  - (a) says the field is named "nowhere else in ... `include/`". The struct declaration (`am_chipset.h:1834`, renamed) is there: admit it.
  - Extend (a) to `tests/` with an allowed list, ideally empty. A suite that reads the stored field directly tests the representation, silently.
  - If Gate 3 keeps prototype E's split into `aud_tick` plus `aud_tick_slow` (`prototype_E.diff`), the latter must be in (a)'s list, or the split must be forbidden.
- **C5: order inside `aud_tick` is unpinned.** (a) lets `aud_tick` name the stored field anywhere in it. Add "in `aud_tick`, no mention of `aud_percnt_stored` precedes the `aud_lazy_pay(` call", or add this to the named blind spots, with a T4 mutant either way.
- **C6: the "four calls" clause does not match E2.** D6 clause 6 and D4 speak of "four `am_chipset_aud_percnt(` calls" in `line_barrier`. E2 has one call in a loop (`prototype_E2.diff`). Fix the form the check looks for.
- **C7: stale text.**
  - **Draft:**
    - D7.1 "Held by D6 clause 7" (`:117`): no clause 7 exists;
    - D5 "the structural check (D6 clause 6)" for whole-representation operations (`:91`): that is now (d);
    - A1.4 repeats a bullet (`:163`, `:165`).
  - **Findings:**
    - §10 item 1 "the structural check's clause 7" (`:293`);
    - §6 "Everything below is prototype **E**" (`:212`), but the harness and the E2 rows are E2;
    - §9 "11 mutants" (`:286`);
    - §11 "`-flto` ... was not measured here" (`:322`), which contradicts §5.3 (`:179`);
    - §12's index lacks the revision-2 files and says "eleven mutants" (`:330-338`);
    - the harness's header comment (`audio_diff.c:5`) still says the counter "is read only at random colour clocks".
  - **Release Document:**
    - "draft revision 1" (`:60`);
    - Q1 still lists "c) anche lo schedule a core" (`:70`), which domande Q1 dropped. The Release Document stands above the questions in §11.1;
    - "a structural check that a new reader cannot bypass" (`:25`) is the claim B3 retired;
    - "ADR-0029 is not amended" (`:34`) conflicts with the draft's Amends (2), an in-place annotation of ADR-0029 D1.
- **C8: two misstatements in the response** (`gate2_response_1.md:9`, `:10`).
  - "Caught ... by the per-line hash" for M3 and M13 contradicts `mutants_e2.txt`.
  - "The original sum is in fact true" is false at reset (R2-B1).
- **C9: what catches M3, M4 and M13 (draft `:130`; domande `:16`).** Say that the structural check catches M3, M4 and M13 by their form ((b)2, T4 (e) and (f)), and that M10, and any defect in the horizon's arithmetic, is caught by the harness alone. Q1 (b)'s cost is then exact: the behavioural evidence for the write ordering, and every horizon-formula defect, would rest on nothing but a name check.
- **C10: the CIA comparison and Q3's numbers.**
  - State that the core-0 figures are one run each against bases that differ by 1.0 % overall and 2.3 % in the forest (§5.10). Lead with the interleaved A/B (audio -5.5 %, CIA -4.6 %, sd at most 0.3 %).
  - Mention that the CIA is ahead on *State of the Art* and *Workbench 1.3* in that A/B.
  - Update Q3's "-11,2 % l'audio, -19,3 % tutti e due" (domande `:32`), or label it as the earlier `main`'s.
- **C11: Q2 should name the board Oracle it omits.**
  - D10 and Q2 skip the board Oracle by his rule. R0558's sheet supports skipping when the PC output is identical (`releases/R0558_Spooky_Core0/tests/target/run_sheet_r0558_it.md:7`).
  - But this kernel's bus code changes and is compiled by a different compiler with `-flto`.
  - Say so in one line, and offer the H-image boot as an option. Then its absence is his decision, not a default.
- **C12: "dispatch width" (draft `:144`; findings `:265`).** Write "the front end's fetch width (up to three instructions a cycle to decode)", which is what the cited extract says.
- **C13: No Magic.**
  - State the bound: `left` is at most 65,534, hence the debt between payments is at most 65,534, and at most 226 with a real clock. Then say why `uint32_t`, or use `uint16_t`.
  - Give T2's density bounds a reason, or adopt the Gate 0 harness's 1 to 2,048 with R0545's.
- **C14: review history in the ratifiable text.** The ratifiable text carries its review history: draft `:3`, `:42-43`, `:68`, `:121`, `:130`, `:158`, "Revision 1 ...", "Gate 2 C1", "Withdrawn". Strip it before ratification, as at R0467 (Release Document completion criterion 1).
- **C15: two meanings of "debt".** Manifest v2.2's history excludes "debt" in the sense of a cross-process timing debt (`:14`; `:2041`, "a per-line budget with debt"), and the bus already has `cycle_cck_debt` (`am_machine.c:1260`). Add one sentence in D2: `aud_lazy_debt` is a representation counter internal to one engine, never time owed between processes.
- **C16: invariant 3's premise is held by grep only.** Invariant 3 rests on `aud_per`'s writers: the AUDxPER case `:1873` and reset. Add them to D6 (c). It is ADR-0041's premise, and is held today only by grep (D7.2).
- **C17: Gate 3 and Gate 4 bounds.** Carry the response's honest "not fixed" list into the Gate 3 and Gate 4 bounds, in D8:
  - the cores schedule and *Spooky Town*'s `oracle frames`/`oracle audio` on the E2 form (`oracle_E2.txt` ran them on the other three titles only);
  - M15;
  - the machine-level Copper case.

## 8. ADR determination

An amendment, ADR-0041 A1, is required, and the draft is the right vehicle, after ADR-0061 A1's precedent:
- it changes the meaning of ratified state (ADR-0029 D1; ADR-0041 D4's "identical state");
- it withdraws R0481's "nothing is deferred";
- it adds a standing invariant with a structural guard;
- A1.5 gives R-BUS-LAZY's CIA amendment a discipline to cite.

The amendment is not ready to ratify until R2-B1 is applied, along with the "fix before ratification" C items: C1-C4, C7 and C14.

## 9. Gate 2 verdict (recommendation for Francesco's approval)

**BLOCKED.** To re-attempt, revision 3 must:

- fix **R2-B1**:
  - restate invariant 1 with O6;
  - bind T2 to check the stated form, with an observation after each reset;
  - correct the "0 violations" sentences;
- fix **R2-B2**: findings `:36`, "at least 124 colour clocks (node0016)".

It should also apply C1-C4, C7 and C14, which touch the text he would ratify, and C9-C11, which touch his questions.

The mechanism (prototype E2: the debt and horizon counted in calls, payments at O1-O3, a non-mutating accessor for every observer) is exact by construction on every path this review traced. Attempt 1's B1 is resolved, and B3 is resolved in design. A third attempt can be limited to a delta check.
