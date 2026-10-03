# ADR-0066 revision 4 — blind Gate 2, attempt 4 (2026-10-03): FAIL

Reviewer: a fourth subagent (Opus). G1 met (the reset-only record reproduces `am_chipset_reset`, the complete line's row is delivered, the partial line's never); G2 partially; H5, H6, H8 and the minors met. One blocking finding, seven conditions, six minors — all applied in revision 5 the same day.

## Dispositions (the author's, 2026-10-03) → revision 5

| finding | disposition |
|---|---|
| **J1** one pending delta: on the host line S's replay runs at clock 0 of S+1, before barrier S, so S's bits merged a barrier early; on cores the merged set depended on whether Denise had finished | accepted — two accumulators (`due`: every replayed line but the latest; `last`: the latest); the barrier closing S **waits** for Denise to have replayed ≤ S−1 and merges exactly the unmerged lines ≤ S−1; at a k-line boundary the first barrier merges the fold up to S+k−2 and its hash carries it; T3 gains the read between barriers N and N+1 |
| K1 ADR-0044 D2 on cores: Denise must not call the sink | accepted — the bus delivers rows at its hpos-0 hook and at every barrier, in serial order, through `am_chipset_display_line` (which returns the last replayed row); check (5) keeps its predicate everywhere |
| K2 ADR-0037 D5/C3 amended | accepted — in §Amends; Scope reworded |
| K3 `on_frame` suppression on cores | accepted — the bus recognises a `RESET_INSTR` at hpos 226 in the record |
| K4 the reset-only record's digest; the serial's origin; R0517's spec superseded; the D1 (1) entry | accepted — D6, D1, the release document and spec, §Amends |
| K5 29 is headroom by convention | accepted — D1, R-DN1 |
| K6 R-DN4's constraint (no back-pressure inside a line) | accepted |
| K7 the machine reset stamped before `am_timing_reset`; the board's /KBRST inside `on_frame` until R0520 | accepted — D1 (c) |
| minors | accepted (the spec's revision note; "at least"; the empty reset-only record at an exporter's pre-attach reset; the debug assertion met structurally; R-SK12's row; the rewound `cck` across `am_machine_line`, recorded for R0520) |

---

## The report, verbatim
VERDICT: FAIL

This is a recommendation for Francesco's approval. No repository file was modified.

PRIOR FINDINGS:

| # | Status | Evidence |
|---|---|---|
| G1 the image is never reset after a machine reset | MET | The reset-only record reproduces `am_chipset_reset` (am_chipset.c 931–1007). That function zeroes the inputs, `den_sr/hist/out/hold`, `den_cur`, `den_units`, `den_done_*`, `den_line_vpos`, all three buffers and `spr_sr_*`, sets the flags to 1 and runs `den_collide_rebuild`. The Reference's hook (am_bus.c ~176) delivers row M at hpos 0 of M+1. A barrier runs only after that clock (`am_machine_line`, am_machine.c ~868), so the complete line's row is delivered, while the partial line's row never is (no further hpos 0, and `den_done_units`=0). The post-reset row covers clocks 1..226 at vpos 0. Applying the closed entries and then resetting is equivalent (ADR-0054 D1, l.127). |
| G2 the 512-delta queue is not a bound | PARTIALLY MET | The queue is gone, and folding the k merges of one boundary is exact: no CPU runs between them and they share one reset key. But the fold takes in the line whose delta is not yet due, and on cores the merge set depends on the schedule (J1). |
| H1 the Amends list completed | PARTIALLY MET | D1 (3), D2 (b), D4 (b) and D4 (c) are listed and annotation at ratification is promised. The D1 (1) entry still says "merge k queued deltas", which contradicts D2/D4's "no queue". ADR-0037 D5/C3 is changed but not listed (K2). |
| H2 the ADR-0044 D2 boundary | PARTIALLY MET | The host is consistent: the hook stays in `enter_one_cck` and check (5) keeps its predicate. On cores D3 has "Denise's process calls `on_line`", which is the participant-to-sink edge ADR-0044 D2 rejects ("neither the chipset nor any engine calls the sink"). The Amends entry says only "the bus keeps the call site" (K1). |
| H3 the `units > 0` guard | PARTIALLY MET | Met on the host: a `RESET` at 226 gives `den_units`=0, so no row and no `on_frame`, as in the Reference. On cores the bus calls `on_frame` but cannot see `units`; the suppression rule is unstated (K3). |
| H4 barriers paired by serial | PARTIALLY MET | The pairing by serial and `line_index` becoming the serial are stated. The reset-only serial never gets a barrier of its own (the next `am_machine_line` call closes serial M+2), so "its digest … at the barrier whose record it is" has no barrier. The change to R0517's frozen AMBAR1/hash definition is not declared (K4). |
| H5 closure on cores by serial | MET | D3. |
| H6 R-SK11 and release document item 1 | MET | State file row 85 now names owner R0521; item 1 says R-SK11 is not closed here and no longer lists `BPL2–6DAT` entries. |
| H7 capacity for writers outside the slot grid | PARTIALLY MET | Overflow is a status error. But 29 = 256 − 227 is padding, not a count: harness and bench writes at one clock are unbounded. R-DN1 still says "227 / 64 are bounds" (K5). |
| H8 the first executed clock | MET | Phrased on the timing's origin. Minor: "no record is open" before attach conflicts with records being bus-owned from init. |
| m: D7 (15) three setters | MET | Init, reset and `den_tick` in their new homes. |
| m: D7 (18) init allowed, rule over functions | MET | Stated. |
| m: where a quiet run ends | MET | D2. |
| m: C3 lifetime on cores | MET | Stated, but it is an amendment to ADR-0037 C3 (K2). |
| m: closure passed to ADR-0069 | MET | D3. |
| m: tools/research in R-DN2 | MET | R-DN2. |
| m: Liveness note's CCK figure | MET | 131,072–262,144 CCK; should read "at least" (minor). |
| m: §17.3 line-start clause | MET | Amends D1 (3). |
| m: R-SK12's vehicle | MET | Consequences. Register row 86 not updated (minor). |

BLOCKING FINDINGS:

J1. D4 / D2 "Records in flight": the single pending delta merges line S's bits one barrier early on the host, and the merge set depends on the schedule on cores.
- **What the ADR says.** Each line's delta is ORed into the one pending delta "as its replay ends". The barrier closing serial S merges "the pending delta of the lines up to S−1 whose replays have ended, which on the host is exactly line S−1's", then clears it.
- **Why that is wrong on the host.** Line S's replay runs at the first clock of line S+1, inside `enter_one_cck` (D2). R0517's barrier S runs only after `cck/227` has advanced, i.e. after that clock has executed (am_machine.c `am_machine_line` ~860–874). So at barrier S, line S's bits are already folded in. Merging and clearing "the pending delta" puts line S's collisions into `CLXDAT` at barrier S. Manifest §17.6 and ADR-0063 D4 (b) / R-SK2 put them at barrier S+1. Once folded, the lines cannot be separated, so the rule "up to S−1" cannot be implemented as written.
- **The same flaw at a k-line boundary.** Line S+k−1, replayed inside the step, would merge at this boundary instead of the next.
- **Why it is blocking on cores (§4.4).** "Whose replays have ended" makes the merged bits, and so a CPU `CLXDAT` read in line S+1 and the barrier hash, depend on whether Denise happened to finish. The host and cores would not be one machine.
- **The spec inherits the defect.** `specs/denise_process.md` §3–§4 folds at replay end and merges the whole of `clx_pending`. T3 tests no read between barrier N and N+1, so it would not catch it.
- **Fix.**
  - Barrier S waits (at the barrier, as ADR-0063 D1 (1) allows) until Denise has ended every replay of serial ≤ S−1.
  - It merges the fold of exactly the unmerged lines with serial ≤ S−1.
  - Line S's delta is held apart, e.g. a second accumulator folded in after barrier S's merge.
  - State which of the k barriers' hashes carries the folded merge (D6).
  - Add to T3 a read between barrier N and N+1 that must not see line N's bits.

CONDITIONS:

K1. Amends / ADR-0044 D2: declare the cores case. Either Denise's process calls `on_line` (an exception to "neither the chipset nor any engine calls the sink", with its §14.3 justification, and check (5)'s replacement, since it becomes vacuous there), or the bus delivers rows at the barrier. Also reconcile D3's "not through `am_chipset_display_line`" with "`am_chipset_display_line` reads Denise's process": the accessor must return the last replayed row (the current buffer, `den_units`, the record's stamps), and the host replay must precede the hook at hpos 0.

K2. Add ADR-0037 D5 and C3 to Amends. The accessor's buffer and stamp change, and on cores the lifetime becomes the duration of the `on_line` call. The Scope line's "ADR-0037 … not touched" is then inaccurate.

K3. D3 on cores: the bus must suppress `on_frame` on the same predicate. Say how it decides: a row has zero units iff the record holds a `RESET_INSTR` at hpos 226.

K4. D6 / H4:
- Say which barrier, if any, hashes a reset-only record's digest.
- Say where the serial starts at `am_machine_init`.
- Declare in R0518's release document and spec that it supersedes R0517 `line_loop.md` §1, §3 and §5 for the new machine (AMBAR1's `line_index` becomes the serial; `oracle barriers` reports serials).
- Fix the Amends D1 (1) entry ("k queued deltas" → the fold).

K5. Capacity: call 29 what it is, 256 − 227 headroom by convention, with overflow a status error for the unbounded writers (harness and bench). Update R-DN1 to 227 + 29 / 64.

K6. R-DN4: on cores the bus cannot wait for Denise inside a line (§13.5, ADR-0063 D5). A single step closes at least 577 records with no barrier, so the record queue's depth is not a free choice for *Components on Cores*. State the constraint: no back-pressure inside a line; the depth must cover a maximal step's line ends, or records with no entries must be compact.

K7. D1 (c): stamp the machine reset's `(serial, hpos)` before `am_timing_reset` runs (`am_machine_reset` resets the timing first, am_machine.c ~159). Note that until R0520 the board's /KBRST runs inside `on_frame` (main.c ks_field ~2415), i.e. mid-step at hpos 0 after the replay, not "at a barrier".

MINOR:
- The release document says `specs/denise_process.md` was drafted against revision 3; the spec's header says revision 4. Reconcile them.
- D2: "577–1,155 line ends" should read "at least": display and other DMA lengthen the step. ADR-0036 l.875's "128 K words" is ADR-0036's own slip (65,536 words); ADR-0066's figure is right.
- H8: records are bus-owned and exist from `am_machine_init`. An exporter reset before attach therefore closes an empty reset-only record; say so instead of "no record is open".
- ADR-0063 D5's "a debug build asserts no other read": state how Denise's process meets it, e.g. the replay's functions take only `am_denise_t` and the record, so no `am_chipset_t` is reachable.
- State R-SK12's disposition concretely in register row 86: does R0518 move the taps into `am_machine_t` when it revises the `sizeof` assertion?
- After a mid-step machine reset (the board's /KBRST inside `on_frame`), R0517's `am_machine_line` computes `now_index − start_index` across the rewound `cck`. Record it for R0520, which moves the reset to the barrier.
