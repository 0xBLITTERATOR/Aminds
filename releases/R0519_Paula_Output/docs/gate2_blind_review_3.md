# ADR-0067 revision 3 — blind Gate 2, attempt 3

Reviewer: the `gate-architecture-review` subagent (Opus 5.5, frontmatter
default; it could not read the effort level from the settings files), blind,
2026-10-03, against revision 3, its release document and spec, attempts 1–2
and their dispositions, the Manifest, the Roadmap, ADR-0063/0066/0045/0046,
R0518's spec and the code. Verbatim, followed by the dispositions.

---

**Verdict: FAIL.** One finding is blocking under Manifest §6.4: R-PA2 attributes to §36.2 a claim that §36.2 does not make, and its own list of tests contradicts that claim. The fix is one line. Apart from that, the engineering in revision 3 is sound. Every sample is bit-identical to the Reference's and is delivered by the same step boundary on every path asked about. Fix finding 1 and apply conditions 2–7, and the review expects PASS WITH CONDITIONS.

## Were attempts 1 and 2's dispositions applied?

| Attempt | Finding | Applied in revision 3? |
|---|---|---|
| 1 | 1 (field partition) | Yes: Context fact 3, D3 (ii), D5, release document lines 41–50, spec T2/T4. |
| 1 | 2–9 | Yes. One gap: condition 6's reset-only digest list does not survive a trailing reset-only record (finding 3). |
| 1 | 10–14 | Yes. |
| 2 | 1, 2, 3 | Yes. D2 cites ADR-0066 D1, D2 and R0518 spec §8 (§8 carries the pool and the flag; R-DN1 the rule). D5 cites spec §6 T5 and §8. |
| 2 | 4 | Yes; all seven clauses in §Amends, quotations match. Two clauses still missing (finding 5). |
| 2 | 5, 6, 8 | Yes as worded; new questions on the overflow flag's writer (finding 4) and the digest list's persistence (finding 3). |
| 2 | 7 | Yes. |
| 2 | 9–12 | Yes. |

## Answers

**(1) Bit-identical samples, delivered by the same step boundary: yes, on every path.** Arithmetic: the stage reads only `aud_outsample[x]` (int8, `am_chipset.h:1867`) and `aud_vol[x]` (u16, `:1825`); clamp and scale `am_chipset.c:7740–7745`, filter `:7662–7710`; the only state `aud_flt_*`, zeroed only by `am_chipset_reset` (`:683–697`); the TAP at the Reference's point `am_bus.c:240`, after the tick (`:108`), the drive (`:154–160`) and the row delivery (`:189–193`). RESET instruction: the entry precedes `am_chipset_reset` (`am_machine.c:520–521`); within one clock the TAP is appended inside `enter_one_cck` before the CPU's grant. Machine reset: the entry before `am_timing_reset` (`:173–174`); the reset sequence runs cck 1..20 and `am_timing_tick` increments before the test at `am_bus.c:240`, so no tap. Board /KBRST inside `on_frame`: the ring is emptied before `am_bus_deliver_rows`, so (iv) finds it empty; after the nested reset `:240` tests cck = 20, no tap; the Reference identical. Field partition: `on_frame` sets a flag (`refexport.c:145`), the F line after the call returns (`:313–336`); `am_machine_line` stops after the step in which the serial changed (`am_machine.c:901–908`), the step containing the wrap; taps before the wrap delivered at the hook, taps at and after it by (ii); k-line steps, even across two wraps, behave the same. Attach/detach: (iii) matches `bus->audio` tested at the tap (`am_bus.c:259`); the exporter attaches at `:273`, detaches at `:362` after the loop. No sink: released undelivered, filter runs (ADR-0045 A1.D1). Deferred: per-boundary counts equal the host's.

**(2) Capacities.** Record bound proven: 4 cadence clocks per line; `k_timing_reset` {132, …} (`am_cpu.c:1302`), RESET entries ≥ 66 CCK apart, ≤ 4 per line with the first at hpos ≤ 28; plus 1 machine reset: 9 against 16. Check sites named; one location misstated (finding 8). Ring proven for host and deferred schedules; depth 8 also absorbs one failed hpos-0 delivery. Reset-only digest list: the bound does not persist across calls (finding 3) and is a convention without an owner (finding 6).

**(3) Hash placement deterministic**: serial, reset-only digests (Denise's then Paula's per record), Denise's record digest, Paula's record digest, mask — extending `am_machine.c:865–868`. Unspecified: the digest's field order and the cursor's exclusion (findings 4, 9).

**(4) §Amends**: the ten listed clauses match their ratified texts (ADR-0046 D2 82–103, D6 210–235; ADR-0045 A1.D4 331–341; ADR-0063 D1 36, 58–59, 83, D4 (c) 124, R-SK7 203; ADR-0066 D3 101, D6 127). Two changes undeclared (finding 5).

**(5)** Two faulty citations (findings 1 blocking, 2); every residual has owner and trigger except the new digest cap (finding 6); no Manifest conflict (§17.6, line 2034, discloses "synthesised one line behind" as an upper bound; the cores wait is at the barrier, permitted — §17.3 line 1536 and ADR-0063 D5 forbid waits only inside a line).

## Findings

**1. BLOCKING (§6.4): R-PA2's parenthetical misstates §36.2.** ADR-0067:261 "under Manifest §36.2 (frozen release tests never edited, retargeted or replaced)". §36.2 (Manifest:3749–3758) says frozen artefacts "must not be modified" and "any correction or evolution must occur through a new release"; it says nothing of retargeting or replacement. Read literally the parenthetical forbids retargeting, which R-PA2's own last item does. The intended rule is ADR-0066 R-DN2's (0066:208, "never edited — they are retargeted to `aminds_reference` in CMake or replaced"); the comma where R-DN2 has an em dash inverts it. **Fix:** "under Manifest §36.2 (frozen release tests are never modified; per ADR-0066 R-DN2's rule they are retargeted to `aminds_reference` in CMake or replaced by R0519 tests)".

**2. CONDITION (§6.4): the release document quotes the Roadmap inexactly.** R0519 doc:5–6 quotes "Denise and Paula's output stage detached", which appears nowhere else; the Roadmap carries the substance at line 290 ("**Paula's output** detached: the output stage (mix, filter, sink)…") and line 296 ("The Scanline Skeleton detaches Denise and Paula's output"). **Fix:** quote verbatim or drop the quotation marks.

**3. CONDITION (§4.4, ADR-0066 D6): a trailing reset-only digest is discarded.** `reset_digests` is local to `am_machine_line` (`am_machine.c:886`); digests popped after a call's last barrier are lost at return (`:940–950`). Reachable: `am_machine_reset` from a display sink's `on_frame` during `am_machine_line` (the board until R0520, or any host consumer): line 104 closes L, `on_frame` (`:192`) runs `am_bus_den_machine_reset_begin`, pushing L+1 reset-only; the FIFO holds [L, L+1 ro]; L gets its barrier, L+1's digest goes into the array, the function returns; L+1's digest is never hashed, contrary to ADR-0066 D6 ("hashed at the first barrier whose serial is greater than its own"). An R0518 defect, latent today (no exporter path; the board does not call `am_machine_line`); D4 doubles the list and asserts completeness on top of it. **Fix:** the pending list lives in `am_machine_t` and persists across calls until the next barrier, the cap and error applying to it; record the R0518 divergence in the live register with an owner (R0519 Gate 3) and a trigger.

**4. CONDITION (§15.6, ADR-0063 D2): two writers cross the ownership split.** (a) The cursor `replayed_n` is a field of the bus-owned record (ADR-0067:79, spec:6) that Paula writes; ADR-0063 D2 (line 95) makes the record "append-only during the line and read-only after the barrier"; the cursor depends on the schedule and must never enter the digest. (b) A ring overflow is detected at production (Paula's write), but `samples_overflow` lives in `am_bus_t` (ADR-0067:116–118, spec:12–13); ADR-0066 D3 avoided this by making "Denise never blocks on a full ring" a theorem. **Fix:** the cursor in `am_paula_t` as one (serial, index) pair, excluded from the digest; the overflow flag Paula-owned and read by the bus, or overflow stated unreachable by the alternation proof except on the disclosed error paths.

**5. CONDITION (§6.3): two changes undeclared in §Amends.** (a) ADR-0045 D3 (0045:85–110) defines `am_chipset_audio_output()` over `am_chipset_t`, volume "read LIVE at call time", "the audio analogue of `am_chipset_display_line`"; an accessor over `const am_chipset_t *` cannot move, its arithmetic is re-expressed over TAP entries; ADR-0067 does not say whether `am_chipset_audio_output` and `am_chipset_audio_filter` stay in `am_chipset.c`; checks (6) and (8) exclude `am_chipset.c` as the defining file, so a live call reintroduced there would go uncaught. (b) ADR-0045 A1.D1 (0045:266–270) requires a `_Static_assert` beside the coefficient table tying it to `AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK`; it must move with the table. **Fix:** amend D3 (the accessor retired for the new machine; the TAP entry's function in `am_paula.c` applies the same expressions to the recorded raw volume, the live value at the tap clock) and A1.D1's assert site; D6: neither symbol has a caller anywhere in `src/machine`.

**6. CONDITION: the 128-digest cap is a convention.** API callers can call `am_machine_reset` any number of times between two `am_machine_line` calls (ADR-0067:139–141); the cap is chosen, as R-DN1's 29 entries of headroom are. **Fix:** record it as R-PA3 or in R-DN1's row; owner R0519; trigger: any harness or driver that reaches the cap.

**7. CONDITION: the spec lacks the plumbing D3 and D5 require.** Spec §1:14 gives `am_bus_t` only the pool pointer; the bus also needs `am_paula_t` for (i) and (iii); `am_bus_den_defer(bus, pool, n)` (`am_bus.c:1183`) takes Denise's pool only; D3 (i) does not say the close skips processing under the deferred schedule. **Fix:** add the pointer, give `am_bus_den_defer` its Paula argument, say "(i) on the host schedule only".

**8. NOTE:** the overflow flag is `am_chipset_t.den_record_overflow` (`am_chipset.h:2755`; set at `am_chipset.c:37,46`, `am_bus.c:1142,1213`), not "the bus's" (ADR-0067:70).

**9. NOTE:** name the digest's fields (e.g. `kind`, `hpos`, `outsample[0..3]`, `vol[0..3]`, zero payload for RESET), as ADR-0066 D6 names Denise's.

**10. NOTE:** "C7" is not in ADR-0046's text (only R0438's `adr_history.md` and the script); cite "ADR-0046 D6 (R0438 condition C7)".

**11. NOTE:** name Paula's bus-side state (read index, overflow flag, records) as untouched by `am_bus_reset` and `am_chipset_reset`, extending ADR-0066 D1's exclusion; today's `am_bus_reset` (`am_bus.c:462–502`) complies.

**12. NOTE:** on cores (iii) and (iv) are waits too, admissible at step boundaries; declare them. Add to Alternatives a stamp-keyed partition with no barrier wait on cores.

**13. NOTE:** a pool slot should be reused only after both Denise and Paula finished it; `bus_den_open` checks only Denise's pending count (`am_bus.c:1139`) — sufficient on host and deferred schedules, to be stated for cores under R-DN4.

**14. NOTE:** spec T5's 17th entry cannot be produced by the machine (bound 9); it needs a test-only append path.

**15. NOTE:** the state file's R0519 row (`SCANLINE_SKELETON_MILESTONE_STATE.md:79`) is stale ("the sample one line behind", revision 1's partition reasoning).

Boundaries: §14.2/§14.3 kept; §14.4 declared; §15.6 ring split correct, cursor and overflow flag not (finding 4); §16.2/§16.3 kept; §4.4 holds subject to finding 3. Re-attempt: repair finding 1, apply conditions 2–7.

---

## Dispositions (applied in revision 4)

| # | disposition |
|---|---|
| 1 | Accepted: R-PA2 reads "under Manifest §36.2 (frozen release tests are never modified; per ADR-0066 R-DN2's rule they are retargeted to `aminds_reference` in CMake or replaced by R0519 tests)" |
| 2 | Accepted: the release document quotes Roadmap v2.1 line 296 verbatim |
| 3 | Accepted: the pending reset-only list moves into `am_machine_t` and persists across calls; the R0518 divergence is recorded as **R-DN7** in the register (owner R0519 Gate 3, which rewrites the list; trigger: R0519 Gate 3's entry) |
| 4 | Accepted: the cursor is `am_paula_t.cursor` (serial, index), excluded from the digest; the sample-overflow flag is Paula-owned (`am_paula_t.ring_overflow`), read by the bus |
| 5 | Accepted: §Amends adds ADR-0045 D3 (the accessor retired for the new machine) and A1.D1's assert site; D6 requires no caller of `am_chipset_audio_output` or `am_chipset_audio_filter` anywhere in `src/machine` |
| 6 | Accepted: R-PA3 |
| 7 | Accepted: the spec adds the `am_paula_t` pointer, `am_bus_den_defer`'s Paula pool argument, "(i) on the host schedule only" |
| 8–15 | Accepted as worded |
