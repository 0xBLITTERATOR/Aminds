# R0553 — Gate 2, blind Architecture Review 1: ADR-0042 Amendment A1 (draft revision 1)

- **Reviewed:** `releases/R0553_Denise_Replay/docs/adr_0042_a1.md` (DRAFT rev. 1, untracked in `main` at `dcea0afe`), with A1.3 (the collision set-bit walk).
- **Reviewer:** the `gate-architecture-review` subagent. The model in force is **Opus 5.5**, the frontmatter default (`model: opus`). The Machine Timing override does not apply; that phase closed on 2026-08-24. The project `.claude/settings.json` has no model pin. The user-level `~/.claude/settings.json` reads `"effortLevel": "high"`, so effort is high, not Max. Nothing was substituted and I saw no fallback.
- **Blind:** no earlier review of this amendment was looked for or read. Every safety argument below was checked against the code at `dcea0afe` and against the ratified ADR texts, not against the draft's own reasoning.
- **Manifest in force:** v2.1. The §7.3 order used is v2.x's: Historical Fidelity, Architectural Correctness, Performance, Maintainability, Reproducibility, Development Convenience, with scanline determinism above the order as a constraint (§4.4). The subagent brief names v1.3; the repository's governing text is v2.1.
- **Authority:** this is a recommendation for Francesco's approval. It is not a gate-pass.

---

## 1. Summary verdict

**FAIL WITH BOUNDED REMEDIATION.**

**The engineering core of A1 is sound.**
- D1-A1's predicate is safe.
- The only state a den_sprites-skipped period leaves different from the ungated machine is `spr_sr_left[n]` of a channel whose two shifters are 0.
- Nothing in the machine, the barrier hash, the rows, the board instruments or any register reads that difference.
- I found no path that can falsify the predicate while the flag is 1, except the SPRx case and the reset, and the reset is harmless.
- A1.3's walk is exact.

**Three blocking items stop ratification as written.** Each has a bounded, text-level remedy:
- **B1:** five citations or quotations do not carry their claims (§6.4).
- **B2:** the choice between D1-A1 and J2 is deferred to a measurement after ratification. That would make the ratified decision conditional.
- **B3:** the amendment carries no Amends/annotation list. Three ratified texts (ADR-0042 D3's justification, ADR-0038 D3's R0433 annotation, ADR-0054 D2) and four code comments would become false for the machine.

**Five conditions (C1–C5) must be met at or before Gate 3:**
- the equivalence test's definition, with the ratified quiet-run key exception;
- the scenarios that kill each mutant;
- the reset path and the test readers;
- A1.3's `__builtin_ctz` against the Coding Standard;
- the restated per-line cost.

---

## 2. Findings

### B1 — Citations and quotations that do not carry their claims (§6.4: BLOCKING)

| # | Draft text | What the source says | Remediation |
|---|---|---|---|
| a | A1.5 item 1: "the skip and the quiet-run guard are unchanged (**that check's guard string**)". "That check" is check 15. | Check 15 (`tests/check_denise_process_structure.sh:310-320`) tests the clear and set sites only. The guard string is **check 17**: `:343-344`, `want_g='h != 0u\|den->den_pf_quiet != 0u\|den->den_spr_quiet != 0u\|rec->e[i].hpos : (upto + 1u)\|den_quiet_run(\|'`. | Write "check 15 (clear/set sites) and check 17 (the quiet run's guard string) still hold, unchanged". |
| b | Scope (line 9): "Its own copy of the predicate (`reference/src/machine/am_chipset.c`) **and the in-tree `src/machine/am_chipset.c`** … stay exactly as ADR-0042 D1-D5 froze them". | Since ADR-0066 the in-tree `src/machine/am_chipset.c` has no Denise engine. `grep -c "static void den_tick\|den_sprites("` gives 0 there and 3 in `reference/`. Its only `den_spr_quiet` is a comment at `:7509`. It holds no copy of the predicate, and it is not "as D1-D5 froze" it. | Drop the in-tree file from the sentence, or say "the in-tree `am_chipset.c` holds no Denise engine since ADR-0066 and is not touched". |
| c | A1.3: "It changes HOW **ADR-0066 D4's "each bit's LAST production"** is computed". | "each bit's LAST production" is the code comment at `am_denise.c:956`. ADR-0066 D4 reads "records, per bit, the **order key** `(serial, hpos, phase)` of its last production". | Quote D4 exactly, or attribute the phrase to `am_denise.c:956`. |
| d | Header: "Gate 2 escalates to Opus in its own right (**rule 13: an amendment to a ratified ADR's predicate**)". | Rule 13 (`CONCURRENT_RELEASE_PROTOCOL.md:136-156`) escalates only on "Gate 0's own dependency analysis conclud[ing] the release introduces genuinely new architecture or new CPU state". "An amendment to a ratified ADR's predicate" is not its criterion. | Cite the Gate 0 finding: research record §4.2, "Either way it is architecture: an ADR, a blind Gate 2 and his ratification". |
| e | J3: "rejected for sprites by D2 itself (24 compares per clock)". | D2 (`0042:175-184`) gives "twenty-four compares **per line**" for the hpos-0 placement. The per-clock rejection, with its reason, is **Alternative (I)** (`0042:482-489`). | Cite Alternative (I). |

### B2 — The D1-A1 / J2 decision is deferred past ratification (§11.1, §6.3)

- **The problem.** A1.4 (J2) says: "Gate 3 measures it on the host, and **D1-A1 is kept only if it reaches the stretches J2 misses**". A1.5 item 5 repeats the measurement as a Gate 3 obligation.
  - Francesco would ratify D1-A1, and a post-ratification number might then replace it with J2. Code never overrides an approved spec (§11.1).
  - A predicate chosen at Gate 3 is a decision the ratification did not see.
- **Analysis (item 4 below).** J2 is safe. But its reach is fixed by the eight horizontal starts, and it is defeated by `hstart ∈ {0, 1} ∪ [441, 453]` on PAL. That includes hstart 0, which a sequential clear of SPRxPOS/CTL/DATA/DATB produces [inferred].
  - D1-A1 reaches every state J2 reaches, by C-3.
  - D1-A1 also reads no field on which the gated and ungated machines differ, so its flag trajectory is identical in both. That is what makes D3-A1's test clean (C1).
- **Remediation, either of:**
  - (i) Decide now: keep D1-A1 unconditionally. Record J2 as rejected, with the hstart-window argument and the flag-trajectory argument. Delete A1.5 item 5, or keep it as an informative measurement with no decision attached.
  - (ii) Measure J2's reach before the ratification sheet, in the R0553 research worktree (the `R0553_COUNT` probe already samples every channel at hpos 0; add `hstart` and `spr_sr_left`). Record the result, then decide.
- **Recommendation:** (i). (ii) may be added as evidence.

### B3 — No Amends/annotation list; ratified texts and code comments become false for the machine (§7.2, §6.3)

Ratifying D1-A1 alone leaves these statements false for `src/machine/am_denise.c`. ADR-0042 itself, at R0433, carried an explicit "Amends, in place and dated" list (`0042:28-50`). A1 has none.

| Where | Ratified or code text | Why it becomes false under D1-A1 |
|---|---|---|
| ADR-0042 D3, `0042:255-259` | "by D1's predicate no converter can reload (none armed), shift (none loaded) or hold a stale `spr_out` …" | An armed zero-data channel **can** reload, and a channel with `spr_sr_left > 0` **can** shift. The conclusion (presence 0, `spr_out` 0) survives; the reason does not. |
| ADR-0042 D4, `0042:286-290` | "the state the skipped steps would have written is state they would have left unchanged (… converters 0 → 0 …)" | D3-A1 restates D4 for the machine, but the amendment does not say that D4's sentence is annotated. |
| ADR-0038 D3, R0433 annotation, `0038:292-310` | "Under that predicate no converter can reload (none is armed), shift (none is loaded) … so D3's step 1 writes nothing" | Step 1 writes `spr_sr_left` in the ungated machine. |
| ADR-0054 D2, `0054:209-211` (and the code at `am_denise.c:1885-1889`) | "No serialiser, history, latch or converter state is touched — under the predicate `den_tick` would not touch it either" | The ungated `den_tick` does touch `spr_sr_left`. |
| ADR-0066 Scope, `0066:4` | ADR-0042 among the ADRs that "keep their arithmetic **as code**, moved into the process" | The machine's predicate now differs from the Reference's. |
| `am_denise.c:401-405`, `:429-450`, `:1005-1007` | "every converter is unarmed, unloaded and holding nothing"; "none is armed … none is loaded"; "It reads eight arm flags, eight converter counters and eight held codes" | All false under D1-A1. |

**Remediation.** Add an "Amends / annotates in place (at Gate 3)" section that names each row above with the exact replacement sense, so that the ratification covers the annotations (ADR-0066's own precedent: "the ratification covers those amendments, annotated inline"). Include the comment updates in A1.5's Gate 3 obligations.

### C1 — D3-A1's equivalence must name the ratified quiet-run key exception and define the comparator

- **D3-A1 as written:** "at every inter-tick instant they hold the same state, except `spr_sr_left[n]` of a channel with both shifters 0".
- **Why that fails against a true ungated comparator:**
  - A1's purpose is to enable quiet runs, and a quiet run needs both flags (`am_denise.c:2164`).
  - `den_replay_range` sets `cur_key = AM_DEN_KEY(serial, h, TICK)` for the run's **first** clock, and `den_quiet_run` calls `den_collide` once (`:2168-2170`, `:1925-1927`).
  - The per-clock comparator sets `work_key[b]` to the key of the **last** in-window clock (`:956-960`).
  - So `work_key`, and after the fold `last_key` and `due_key`, differ on every newly quiet run that covers an in-window clock other than its first.
- **This is ratified, not a defect.** ADR-0066 D2 (`0066:90`): "its single `den_collide` call carries the run's first clock as its key (any clock of the run is equivalent: a reset breaks a run)". Every comparison `keys[b] > den_last_reset_key` in `machine_merge` (`am_machine.c:346-348`) gives the same outcome, because no entry lies inside a run.
- **But a test written to D3-A1's letter will fail, or will quietly exclude fields.** Remediation, in D3-A1 and A1.5 item 2:
  1. **The comparator.** The same TU in a test-only variant, named `*_SELFTEST` so that the structural checks strip it (precedent `AM_DENISE_HOISTS_SELFTEST`, `AM_COLLISION_LUT_SELFTEST`). In it, den_sprites' skip **and** the quiet-run admission ignore `den_spr_quiet`. The flag is still computed, so it is compared too: under D1-A1 its inputs are equal in both machines. The default build stays byte-identical to the A1 build.
  2. **The observation.** State at every clock through `am_denise_continue` (TEST ONLY, `:2272`). Outputs per period through the row: colour, code, presence.
  3. **The compared set.** Every `am_denise_t` field except, by name:
     - the ring and its indices, the cursors and the counters;
     - `spr_sr_left[n]` where both shifters are 0;
     - the collision keys produced inside a quiet run. These are compared by their **order class** against every entry key of the record, or by the merged post-filter mask after `am_denise_take_merge`, not by value.

### C2 — The mutants must have scenarios that kill them; scenarios and invariants are missing

D3-A1's scenario list is "a re-arm and a data write after a gated stretch, and a match that would have come during the gated stretch". A1.5 says "the four new-state scenarios", but only three are named. None of them kills the mutants A1.5 lists.
- **Data terms dropped.** After a write the flag is 0 for the rest of that line, so a sprite displayed in the write's own line runs ungated even under the mutant.
  - **Needed:** a non-zero sprite line held across **at least one hpos 0 with no SPRx entry**, its hstart reached in the following line.
  - Two ways to get it: CPU-written DATA/DATB once, or SPREN shut mid-sprite (node00BE, "will continue to display the line of sprite data most recently fetched", ADR-0028's frozen-gate rule).
- **Add a single-word mutant** (only SPRxDATA tested), killed by DATA = 0, DATB ≠ 0 on the same cross-line scenario.
- **Shifter terms dropped.** Needed: a mid-word CTL disarm (C-DS10) with the word crossing the line end (C-DS7). The bit pair at p = 1 of hpos 0 must be 00 and a later bit non-zero. The mutant gates there and loses visible pixels.
- **`spr_out` term dropped.** This one is **output-invisible**:
  - A stale `spr_out` is overwritten at the next ungated even q before any presence is formed (`:474-582`).
  - It can only be caught by C1's state comparison.
  - Needed: at the end of an hpos-0 tick, `spr_out ≠ 0` with both shifters 0 and the channel unarmed or zero-data. Example: a disarmed word whose last set bit is emitted at p = 1 with trailing zero bits, so the counter is still > 0. State this explicitly so the mutant is not "caught" by luck.
- **The flag's invariant in the machine** (ADR-0042 D5 obligation 2's analogue does not exist for `am_denise.c`; `test_denise_quiescence` links `aminds_reference`, CMake `:1912`):
  - SAFETY: flag ⟹ D1-A1 predicate, at every inter-tick instant.
  - LIVENESS: predicate ⟹ flag, after each hpos-0 tick.
  - The two placement mutants: re-derivation at every clock; re-derivation at the top of the tick.
- **A frozen non-zero counter.** Armed zero-data channels with hstart ∈ {0, 1} (match inside the hpos-0 tick) and hstart ∈ [441, 453] (wrap), then a non-zero DATA write before hstart in a later line.
- **Resets during a gated stretch with a frozen counter.** `RESET_INSTR`, `RESET_MACHINE`, and a reset-only record (`am_denise_process_reset_only`).
- **A newly enabled quiet run** that covers in-window clocks, with CLXCON giving `PF1_PF2`, followed by the merge or a CLXDAT read. The merged mask must be equal (C1).
- **One NTSC line** (the wrap window differs).
- **The cores schedule.** State that the Oracle on `oracle_cores.sh` (A1.5 item 3) is the cores coverage, or run the host test on `aminds_machine_cores_check` too.

### C3 — Complete the safety argument: the reset path, and the machine-side readers

- **The reset path.** D1-A1 says "POS, CTL, DATA and DATB are the only ways a data word becomes non-zero, the channel is re-armed, or its start moves". The reset also moves the start: `am_denise_reset` sets `spr_pos = spr_ctl = 0` (`:2051`). It is reached from `RESET_INSTR`, `RESET_MACHINE` (`:2105-2111`), reset-only records (`:2292`) and init (`:2083`).
  - It is harmless: it sets the flag to 1 (`:2055`) and zeroes every converter, which also erases the counter divergence.
  - But the argument must say so. Write "outside the reset, which re-establishes the predicate and zeroes `spr_sr_left`".
- **Test readers.** D2-A1 item 4 lists the barrier hash, the rows and the registers. It omits the machine-side **test** readers of `spr_sr_left`:
  - `tests/machine/test_denise_sprites.c:2258-2262` (`no_sprite_anywhere`, linked against `aminds_machine`). Under D1-A1, an unarmed channel disarmed mid-word with trailing zeros could hold a frozen non-zero counter where the ungated machine holds 0, and this predicate would read false. The listings it samples (node02CC/02CD) arm no sprite [inferred], so it should not change, but the Gate 3 notes must state that.
  - `:2374-2375` (after reset, 0 in both).
  - Name them, with their status.

### C4 — A1.3: `__builtin_ctz` against the Coding Standard

- The prototype spells the walk with `__builtin_ctz` (`evidence/prototype.patch:167`).
- The Coding Standard, the sibling spec ADR-0001 cites (`releases/R0001_Project_Foundation/specs/coding_standard.md:11-12`), says: "C17 (see ADR-0001). **No compiler-specific extensions** (`-std=c17`, not `-std=gnu17`)". `CMakeLists.txt:10` sets `CMAKE_C_EXTENSIONS OFF`.
- No `__builtin_` exists anywhere in `src/` or `include/` today.
- So "No ADR text names the loop's form" is true, but the form as prototyped would be the project's first compiler builtin in machine code.
- **Remediation, either of:**
  - an ISO C17 lowest-set-bit index (`hm & (0u - hm)` into a 16- or 32-entry de Bruijn table), exact by construction and re-measured on the host;
  - a recorded exception for Francesco.
- Record which, in A1.3.

### C5 — Restate the per-line cost

- ADR-0042 D2 prices the re-derivation at "twenty-four compares per line". D1-A1 is five terms per channel, about forty per line while the flag is 0. That is negligible, but the ratified figure becomes stale.
- **Remediation:** state the new count in D1-A1 and annotate D2's sentence (part of B3's list).

### Notes

- **N1 (precedent).** What is genuinely new is in §4 item 0 below. Record in the state file that A1 is the first machine-only divergence of a cycle-level Denise ADR from the Reference. R0551's ADR-0037 A1 corrected both.
- **N2 (Gate 0 research protocol).** Families A/B are not engaged: A1 changes WHEN, never WHAT. No hardware behaviour is claimed. The one hardware remark, the HAM7 answer in the release document, rests on ratified ADR-0038 (Table 4-6, node00B7: code 00 is transparent).
- **N3 (Roadmap).** *SIMD Paths* names integer NEON. A scalar release inside it rests on Francesco's Q1 (a) and Q2 (a), "nessuna modifica alla Roadmap" (`q_scope_it.md`). That is in scope by his decision, not by the milestone's text. Recorded, not contested.
- **N4 (Gate 4).** Name the board Oracle (per-field hash stream against the host run, §17.8) in the shipped image's sitting, as R0546 (b2) did.
- **N5 (A1.6).** The closing criterion given for R-SPEED-SPOOKY (`T_P ≤ B`, `throttled` = 0 in every valid window) is not in the register row today. Present it as an annotation to the row.
- **N6 (future NEON, Q2 a).** A NEON converter later admitted must start from D1-A1's quiet set. It reads `spr_sr_left` lanes only inside the ungated body, so D1-A1 does not constrain it.

---

## 3. Verified claims (checked against code and ratified text)

| Claim | Evidence |
|---|---|
| D1's predicate is `armed == 0 && spr_sr_left == 0 && spr_out == 0`, evaluated at the END of the hpos-0 tick while the flag is 0 | `am_denise.c:1713-1726`; ADR-0042 D1 `0042:110-118`, D2 `:175-184` |
| A match loads `spr_sr_a = spr_data`, `spr_sr_b = spr_datb`, counter 16 | `:513-520` |
| A shift emits `(sr_b>>15)<<1 \| sr_a>>15` while the counter is > 0, else 0; shifting 0 leaves 0 | `:552-561` |
| C-3 (counter 0 ⟹ shifters 0) holds in the machine, so every D1 state is a D1-A1 state | Writers of `spr_sr_left`: `:519`, `:558`, reset `:2052`. Writers of `spr_sr_a/b`: `:517-518`, `:556-557`, reset. No other writer anywhere (check 18, `check_denise_process_structure.sh`). |
| Under D1-A1's predicate the ungated sprite phase changes only `spr_sr_left`, and the predicate is invariant under it | A zero-data match loads 0/0 and sets the counter to 16; the shift writes `spr_out = 0` and leaves 0/0 (`:516-561`). No other field is written by den_sprites (`:398`). |
| The flag's single clearing site is the SPRx case; DATA arms, CTL disarms; POS/CTL/DATA/DATB and reset are the only writers of the inputs | `:2115-2124`; reset `:2051`; check 15 (`:310-318`) |
| Sprite DMA delivers through the same entries | `spr_deliver` → `am_chipset_custom_write` (`am_chipset.c:4759-4765`) → `den_record` (`:1360-1362`) → REG entry → `den_apply_entry` |
| Other entry kinds touch no sprite field | LANDING → `den_load_words`; COLOR, BPLCON0-2, DIW, CLXCON (LUT rebuild), BPL1DAT (`:2101-2140`) |
| hstart uses SPRxPOS bits 7-0 and SPRxCTL bit 0 only; ATT is read only in the merge (`spr_out`-gated); no ECS bits are modelled | `:513-514`, `:620-637` |
| The skip returns `rgb` with presence 0 at its first statement | `:451-454` |
| The quiet run needs both flags and `h != 0` | `:2164` |
| The barrier hash contains no `am_denise_t` field | `am_machine.c:1257-1360` (groups 0-7); ADR-0066 `0066:179`, "excludes `am_denise_t` entire"; ADR-0069 `0069:116`, "`am_denise_t` whole" excluded from the complete hash |
| No board instrument reads sprite state | `guest.c:1062`, `:1216`, `:1322` read only `replayed_serial` and `colour[0]`; ADR-0080 D3.5 |
| `test_denise_quiescence` and `test_denise_trace` (and the 24 Denise-state goldens) hash `am_chipset_t` and link `aminds_reference`, so A1 cannot move them | `CMakeLists.txt:1912`, `:1942`; `test_denise_trace.c:174-194`. `tools/research/run_guest_hash.c:79` folds `m.chipset.*`, not `m.denise`. |
| The cores schedule runs the same `am_denise_replay` on the same closed records; the flag's trajectory is a function of the record sequence, so it is schedule-independent (§4.4) | `am_cores.c:36-54` |
| `am_denise_continue` changes nothing for A1: CPU entries at h are applied after `den_tick(h)` in both split and unsplit replays | `:2159-2186`, `:2272-2288` |
| The collision loop is at `:956-960`; no ADR text names its form; no structural check greps it | ADR-0051 is about `hits`; ADR-0066 D4's text is quoted in B1 c; `check_denise_process_structure.sh` check 14 counts the `clx_work` writers only |
| The Gate 0 figures (41-42 %, 59,166 cycles, 0 SPRx entries, 383 border periods, −42.5 %, −23.1 %, −18.5 % / −38.5 %, 24 Oracle PASS) | `gate0_findings.md` §1.3, §1.4, §1.5, §3.2, §3.3, §3.6 |
| The R0552 figures (110,004 cycles, 114.1 % of B at t = 80; core 0 ≤ 87.5 %) | `releases/R0552_SIMD_Paths_Gate0/docs/gate0_research.md:128`, `:196` (§6) |
| The prototype `R0553_P_SPRQ` is exactly D1-A1's predicate | `evidence/prototype.patch:277-293` |
| §4.5.1 classes real-time behaviour as Historical Fidelity | Manifest v2.1, `:766-781` |

---

## 4. Answers to items 1–7

**0. What is genuinely new.**
- Until now, every Denise gate's proof was state identity: skipped steps would have left their state unchanged (ADR-0042 D4, "converters 0 → 0").
- D1-A1 introduces the first gate whose skipped work **would** have changed state (`spr_sr_left`). Its equivalence is therefore **state identity modulo a declared, unobservable field**.
- It is also the first time the machine's Denise predicate departs from the Reference's while the outputs stay identical. That is exactly the case §17.8 measures.

**Against §7.3:**
- Historical Fidelity: outputs equal by the proof below and by the Oracle; real time improved (§4.5.1).
- Architectural Correctness: holds, once B3's annotations keep the ratified record true.
- Performance: large, −42.5 % host replay on *Spooky Town*.
- Maintainability: a weaker but precisely stated invariant, paid for by C1/C2's tests.
- Reproducibility and scanline determinism: untouched.

**Boundaries touched:**
- Layer Responsibility §14.2, State Ownership §15.6, Component Isolation §16.2: none. The change sits inside one function of one process; no new reader or writer crosses a component.
- No Leakage §14.3: the divergent field is private and is shown to stay so.
- HAL §14.4: none; no SIMD, scan unchanged.
- No Hidden Coupling §16.3: none. The quiet run's dependency on the flag is the existing ratified coupling (ADR-0054 D2).

**ADR.** An amendment of ADR-0042 is the right vehicle (precedent ADR-0037 A1, ADR-0036 A3). No new ADR is needed for A1 itself. A1.3 needs none if it is written in ISO C17 (C4).

**1. D2-A1's claim.** **True for the den_sprites skip.** Every reader and writer was checked (§3).
- `spr_sr_left` is read only at `:552` (the shift) and by D1's predicate, which D1-A1 removes.
- `spr_sr_a/b`, `spr_out`, `spr_armed`, `spr_data/datb` and `den_spr_quiet` have exactly the readers and writers listed in §3.
- Neither `den_fold`, the take/merge nor the ring touches sprite state.
- `am_denise_reset` zeroes everything and sets the flag to 1.
- No barrier, complete or board hash includes `am_denise_t`.
- No snapshot or serialisation of `am_denise_t` exists.
- Gaps:
  - D3-A1's whole-state comparison against an ungated replay also differs in the **collision keys of quiet runs**. That difference is ratified (ADR-0066 D2), not introduced by A1, but it must be named (C1).
  - `test_denise_sprites.c:2258-2262` is a machine-side test reader that must be listed (C3).
  - `check_denise_process_structure.sh` does not hash state. Checks 15 and 17 grep strings A1 leaves unchanged.

**2. Other paths that could falsify the predicate while the flag is 1.**
- **Only the reset**, and it is safe: flag 1, every converter 0.
- LANDING and the other REG kinds touch no sprite field.
- Attached sprites act only through `spr_out` (0).
- No ECS bits are modelled (OCS scope).
- Sprite DMA is SPRx entries.
- `am_denise_init` resets through `am_denise_reset`.
- The draft's sentence must name the reset (C3).

**3. Is D3-A1 the right obligation?**
- **Yes in substance.** ADR-0042 D4's "equivalence at every instant" cannot hold as state identity once A1 skips state-changing work. The right restatement is: outputs identical at every period, and state identical at every inter-tick instant except named private fields that no reader observes. §17.8 then measures it end to end.
- **But** the exception list must include the quiet-run keys (C1).
- A1.5's obligations are **not yet non-vacuous**: the listed scenarios do not kill the listed mutants, and the `spr_out` mutant is output-invisible.
- **Missing scenarios** (C2): a cross-line static non-zero sprite (also DATB-only); a mid-word disarm across hpos 0; the B-2-like `spr_out` witness; hstart ∈ {0, 1} ∪ [441, 453]; resets inside a gated stretch; a newly quiet run with in-window collision and the merge; NTSC; the machine-side SAFETY/LIVENESS invariant with the two placement mutants; the cores coverage.

**4. J2 against D1-A1.**
- **J2 is correct.** Its states are a subset of D1-A1's (C-3), and the same proof applies with the gated counter frozen at 0.
- **Its reach is bounded by geometry.** At the end of the hpos-0 tick, a zero-data armed channel's counter is 0 only if its hstart ∉ {0, 1} ∪ [441, 453] (PAL).
  - Derivation: p = 2·hpos + (q ≥ 2); a match at h finishes 16 shifts at h + 15. The positions after h through the next line's p = 1 number 456 − h, so the counter is 0 iff h ≤ 440, and it is non-zero after a match at p = 0 or 1.
  - A channel left armed by a sequential register clear (POS = 0, CTL = 0, DATA = 0 arms, DATB = 0) has hstart 0, and J2 never fires on it [inferred; *Spooky Town*'s hstarts were not measured].
- **D1-A1 strictly dominates J2 in reach.** Its predicate reads no counter, so the flag trajectory is identical in the gated and ungated machines, which J2's is not. That favours D1-A1 on Maintainability as well.
- **The plan is sound as method, unsound as governance.** A measurement after ratification must not select the ratified predicate (B2). Decide now. Recommendation: D1-A1.

**5. A1.3.**
- **Exact.** It makes the same stores of the same `cur_key` to the same set of indices. The order is immaterial, the indices are distinct, and `work_key` has one writer (core 1 on cores, ADR-0080 D3.1).
- ADR-0066 D4's "last production" is preserved, because later periods still overwrite.
- `clx_work |= hits` is untouched, so check 14 and ADR-0039's "no early-out" row are unaffected.
- No ADR text names the loop's form; I searched ADR-0039, ADR-0051, ADR-0066 and ADR-0080.
- **But** `__builtin_ctz` conflicts with the Coding Standard's "No compiler-specific extensions" (C4). The quotation attributed to ADR-0066 D4 is the code comment (B1 c).

**6. Citations.**
- All file:line citations except those in B1 carry their claims: `:516-520`, `:552-562`, `:1713-1726`, `:2118-2124`, `:2164`, `:956-960`, `am_machine.c:1270-1360`, ADR-0042's Context quotation, D4's title, C-3, §4.5.1, the research figures and R0552 §6.
- B1's five do not: a and b are factual misattributions, c is a misquotation, d misstates a rule, e cites the wrong clause.

**7. Conflicts.**
- No Magic (§7.2): ratified texts and code comments would be left false (B3), and the stale cost (C5).
- §11.1: the conditional predicate (B2).
- The Coding Standard (C4).
- Smallest Correct Change (§6.5): **respected**. A predicate change and a loop change, nothing incidental. B3's annotations are part of the correct change, not refactoring.
- No conflict with §4.4, §6.3 (the amendment is brought for ratification), §14-§16 or §17.8.

---

## 5. Closing question

**"Can Francesco ratify A1 as written once the conditions are discharged, without a further Gate 2 pass?"**

**Yes, provided the remediation stays inside what is specified here:**
- B1: the five citation fixes, as given.
- B2: resolved by keeping D1-A1 **unconditionally** (J2 recorded as rejected with the hstart and flag-trajectory arguments; any measurement informative only).
- B3: the Amends/annotation list added with the rows in the table.
- C1–C5: written into D3-A1 and A1.5 as Gate 3 obligations.

None of these changes the predicate, the clearing site, the skip or the quiet-run guard. The session can check them against this report line by line; no new review is needed.

**A further, focused Gate 2 pass is required if any of these happens:**
- B2 is resolved by choosing J2;
- the predicate's terms change in any other way;
- A1.3 is brought with `__builtin_ctz` under a Coding Standard exception rather than an ISO C17 form. That is a separate decision for Francesco, and it is not covered by this review's verdict on A1.
