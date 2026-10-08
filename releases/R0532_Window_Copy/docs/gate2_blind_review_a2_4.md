# ADR-0072 Amendment A2 — blind Gate 2, attempt 4

Reviewer: the `gate-architecture-review` subagent on **Opus 5.5** (recorded rule-14 deviation, as attempts 1–3), blind, on 2026-10-08 against revision 4 at `bf86fac2`. Recorded verbatim below (the reviewer has no Write tool).

---

**Model in force: Opus** (Opus 5.5, `claude-opus-5-5`). This is a recorded rule-14 deviation from the Sonnet default, as in attempts 1–3. I could not observe the effort setting. The review was blind: no edits, no commits, no files created. I ran Python only with `-I -B`, and `git status` is still clean (no `__pycache__`).

# R0532: blind Gate 2 of ADR-0072 Amendment A2, attempt 4 (revision 4 at `bf86fac2`)

## Verdict: **FAIL**, on one narrow blocking finding (a recommendation for Francesco, not a gate-pass)

- **Fixed by revision 4:**
  - Attempt 3's B1 is closed. The floor and centre no longer move with the sitting.
  - B2 is fixed truly in all four places.
  - C1–C3 and m1–m6 are applied.
  - All the arithmetic checks.
- **What still fails (R4-B1):** revision 4 prices the residual `r` at 1/3 cycle an instruction and calls that price a physical lower bound. It is not one.
  - The text says the serial-phase assumption "is not used" for `r`, which is false.
  - On that basis Q5 tells Francesco that only the surplus side is non-conservative.
  - A shortfall of up to about 1.8 points can therefore be excused through `r`, and K then freezes. That is the same size as attempt 3's slip-through. The difference is that this one is recorded.
- **The fix is text-level** unless Francesco picks the option. No number in the worked values changes.
- **Re-attempt scope:**
  - spec r3 §6: the price-list bullet, the last sentence of the serial-phase paragraph, the slip-through paragraph;
  - A2: Context 4 (the sentence on the `r` price), the Register (R-LAYOUT-LOTTERY), Q5.
- If Francesco prefers attempt 2's precedent and treats this as a condition, that is his call.

## What I verified myself

| claim | how | result |
|---|---|---|
| code and ratified texts unchanged | `git diff --stat 445d0968 bf86fac2 -- src include tests tools CMakeLists.txt reference docs/adr …/window_copy.md …/R0532_Window_Copy.md` | empty ✓ |
| field = 312 lines with LACE clear; `frame` counts fields | `am_timing.h:113` (312u); `am_timing.c:74-80` (base + `lof`); `:181` (`frame += 1` at the vpos wrap); the `lof` forcing just below (`lace ? lof^1 : 0`); `guest.c:1103-1104` prints `m->timing.frame` | ✓ |
| Denise copies once per non-reset record | `am_denise.c:2150` (`reset_only` return), `:2169-2171`; called on the same core from `am_bus.c:1221` (cores 1–3 parked, `boot.S:7`) | ✓ |
| log copy only on window lines | `am_bus.c:1430-1431` (vpos test), `:1439` (copy); `am_chipset.h:1400-1401` (44, 256) | ✓. The rows outside the window still call `memcpy` with length 0. The cost is the same in both images and negligible |
| 256 lines of 313 is a lace bound | `main.c:3568` `_Static_assert(… FIRST_LINE + … LINES <= 313u)` | ✓, but uncited (m-c) |
| per-line counts | `logs/r0532a2r2_instr_ctl.log`, `_cand.log` | ✓ 21,957 + 1,629 and 1,002 + 881. Constant across all four parities |
| `dI_s` | 20,955 × 312 = 6,537,960; 748 × 256 = 191,488; sum 6,729,448; F = 17,734,475 ÷ 70,824 = 250.403 | 1.68507 × 10⁹ ✓ |
| `frame=` steps | third series of `r0528_P1.log` | 250 or 251 ✓. frame(120) − frame(60) = 3,004 ÷ 12 = 250.33, within one boundary field ✓ |
| worked values | recomputed by hand | g_f 4.4634; g_c 6.9004 (7.261 / 6.767 / 6.346 at IPC 1.909 / 2.036 / 2.16); band 3.963–7.400; H1 X 6.968 × 10⁸; g = +1.5 X 3.656 × 10⁸ (r alone −1.097 × 10⁹); H2 Z 2.289 × 10⁸; C2 probe Z 1.2132 × 10⁸, factor 1.2085, 10 %–17 %; slip-through X 2.391 × 10⁸ against 2.0 × 10⁸; P1 edge 1.792 points; τ in cycles 6.67 × 10⁷; 1 − 0.05^(1/12) = 0.2209; R0460's flip 23.9 × 10⁶ a window. All ✓ |
| B2 | `r0528_P1.log:28`, `:104` (wbtest banners); `:167`; `:180` (the REWOUND line); 33 lines, t = 5–165 | ✓. Steady state 80 79 79 78 77 79 89 76 76 77 78 78, mean 78.83 ✓ |
| B2 citation lines | R0528 `gate4_board_sitting.md:9`, `:16`, `:17` | `:9` ✓ (control run). `:16` is the `pres_inline` bullet and **`:17` holds the caveat**: the revision is right and the brief was wrong ✓ |
| m1 | `python3 -I -B a64.py --selftest` and with `-O` | 15 "ok" lines, rc 0 both ✓. No `__pycache__` |
| m4 | `board_compare.sh:20-22`, `:36-41` | ✓ |
| m6 | `main.c:1220-1228` (absolute deadline from priming), `:1353-1365` (one pass when past) | ✓, but see C3 |

## What is genuinely new; ADR count

Nothing architectural is new in revision 4. Only the pass rule and the descriptions change. The count stands: **no new ADR number; ADR-0072 A2 plus in-place annotation of ADR-0057 D2.2 and D6.0.**

## Attempt 3's B1: what is now right

- The floor and centre come from the static count. `dI_s` is deterministic from the ELFs and the `frame=` field, which no layout can move.
- Attempt 3's probe (g = +2.5, r = −0.6 × 10⁹, M = 0) is now a shortfall with X = 2.391 × 10⁸ against a bill of 2.0 × 10⁸, so it goes to Gate 3 ✓. Nothing passes unrecorded: `r` is reported every window and named above τ.
- The counting basis is right for this title. LACE is clear on every *State of the Art* status line in all three logs. `frame` is a field counter. The two unverified assumptions (units ≥ 898; one row per line) are small and enter `r` (m-d).

## BLOCKING

### R4-B1: the `r` price is presented as a lower bound that its source does not carry, and Q5 tells Francesco the shortfall side is safe on that basis (Manifest §6.4)

**What revision 4 says:**
- `window_copy_r3.md:167`: "1/3 cycle each — the fetch ceiling, hence *at least* that many cycles: an `r` instruction cannot have cost less. This is a lower bound on the price, not an estimate: on the shortfall side an under-count makes an excuse harder (the safe direction)".
- `:162`: "For the instructions that are not the copy (`r`) this assumption [serial phase] is not used: they are priced … as a *lower* bound".
- A2 Q5: "at least that: the fetch ceiling … **One direction is not conservative** … on the surplus side".
- The same wording appears in Context 4 ("at least 1/3 cycle for each instruction of r") and in the R-LAYOUT-LOTTERY trigger ("at least 1/3 cycle each").

**Why it is false:**
- The cited extract (`a72_trm_r0p3_fetch_unit.txt:10`, "up to three instructions per cycle") bounds a window's *total*: Y ≥ I/3. It does not bound a *marginal* instruction.
- At the control's IPC of about 2, about a third of fetch bandwidth is idle on average. Extra instructions off the critical path (spills, moves, address arithmetic in regenerated handlers) can cost well under 1/3 cycle, down to zero [inferred].
- "At least 1/3 cycle per `r` instruction" therefore *is* the serial-phase assumption. Attempt 3 said so: "least safe exactly for these interleaved handler instructions". The revision answers that observation by denying it.

**What follows:** if the true marginal cost c_r is below 1/3, the shortfall side is the non-conservative one. If c_r is above 1/3, the surplus side is. Francesco is told only the second.

**A slip-through (mine):** g = +2.6, M = 0, r = −0.70 × 10⁹ (inside P1).
- Y_K = 9.66495 × 10⁹, so X = 2.266 × 10⁸.
- E_s(10) = 2.333 × 10⁸ ≥ X, so the shortfall is **attributed**: "K is not returned to Gate 3 for it", and K freezes.
- If those 0.7 × 10⁹ instructions cost less than about 0.32 cycle each, then a 1.86-point shortfall below the copy's own floor (4.463 − 2.6) is unexplained and should go to Gate 3.
- With `r` at P1's edge, r alone excuses any g in [2.546, 3.963).
- **Mitigation that keeps this narrow:** it is recorded (R-LAYOUT-LOTTERY with the numbers) and R-PRES-COPY stays open. That is why the fix can be text-only.

**Required:**
1. Remove "cannot have cost less", "lower bound" and "this assumption is not used" in the five places above.
2. State 1/3 as a **declared price**, the way R0460's 10–20 cycles a mispredict are declared. It sits below the control's average 1/IPC_C ≈ 0.5, and it is not a bound.
3. State **both** directions in Q5, with the magnitude on the shortfall side: up to 2.33 × 10⁸ cycles, about 1.8 points, over-excused at P1's edge.
4. Let Francesco choose between two options:
   - **(a)** keep 1/3 knowingly; or
   - **(b)** tier the `r` price like the mispredicts. On the shortfall side, `r` counts only in E_s(20), so an excuse carried by `r` is "undetermined" and goes to Gate 3 unless he rules. On the surplus side, use 1/3 in E_u(10) and 1/IPC_C in E_u(20), so more surpluses are undetermined and R-PRES-COPY stays open.

   With (b), recompute the `r` rows of both hypotheticals and the slip-through paragraph.

## Conditions

**C1: R-PRES-COPY can close on an instruction-carried layout gain inside the band.**
- An inside outcome (or a surplus that is not flagged) with r > 0 still closes R-PRES-COPY; `r` is only "named".
- Example: g = 4.0 (inside), r = +0.6 × 10⁹.
  - Remove r's ≥ 2.0 × 10⁸ cycles: Y_K goes from 9.4937 × 10⁹ to 9.6937 × 10⁹, so g′ = 2.37.
  - That would be an unattributed shortfall going to Gate 3. Instead the copy is "as predicted" and the row may close with Part R.
- Q5's disclosure ("R-PRES-COPY could close with a layout-assisted gain left unflagged") covers the consequence, but only names the surplus side.
- **Fix:** make an `r` > 0 that is named (|r|/3 > τ in cycles) keep R-PRES-COPY open, in the Closing text and the Register. Alternatively, name the inside-band case in Q5 for Francesco to accept.

**C2: two worked rows break P1.**
- Hypothetical 1's rows `+50 / −0.9` ("attributed") and `+30 / −0.9` have |r| = 0.9 × 10⁹ > 0.7 × 10⁹, so P1 fails and they go back to Gate 3 "whatever `ratio` did".
- The row "attributed: K retired 0.9 × 10⁹ more …" contradicts the decision table and the slip-through paragraph's own "past P1's edge".
- **Fix:** use r within ±0.7 × 10⁹ (for example −0.6: E_s(10) 7.0 × 10⁸ against 6.968, attributed; and 5.0 against 6.968, undetermined), or mark the rows "P1 fails".

**C3: V's "`ratio` ≤ 99 in every window" voids falsely and does not prove what it claims.**
- The t = 5 window reads 99 in both *State of the Art* logs (`r0532_A1.log:68`, `r0528_P2.log:68`). The cumulative deficit there is only 0.05 s (my arithmetic from the ratios), so the governor very likely waited in that window and still printed 99. A 100 would void a valid part.
- Conversely, ≤ 99 in a window does not exclude a wait within it.
- What actually guarantees no waits in steady state is the cumulative deficit: 11.6 s at t = 60, 30 s at t = 120 in A1, against a 20 ms field.
- **Fix:** apply the clause to the steady-state windows only, and state the cumulative-deficit test, computed from the ratios, as the reason.

## Minor notes

- **m-a.** The LACE evidence "`$0302`, `$A302`, `$2200`, `$3200` [read: third series]" is mis-sourced. `$0302` and `$A302` occur only in the wbtest series (none after `:180`). The third series reads `$0200`, `$1200`, `$2200`, `$3200`, `$4200`, `$5200`, `$6200`, `$C200`. All of these have LACE clear, so the claim stands.
- **m-b.** A2 *How a failure is read* still says DAMAGED means void. Align it with spec Part 3's m4 rule: DAMAGED followed by a FAIL (exit 1) goes to Gate 3.
- **m-c.** Cite the "44 + 256 ≤ 313" assert: `src/hal/rpi4/main.c:3568`.
- **m-d.** The two [inferred] `dI_s` assumptions (units ≥ 898 on window rows; one Denise row per line) can be made [measured] on the host at Gate 3, from `rows_produced` and the window rows' `units` over a *State of the Art* run. Part 3 makes the board's state equal to the host's.
- **m-e.** P1's "the same band" as revision 3: 0.985–2.385 against 1.0–2.4. Say "re-centred".

## Status of attempt 3's items

| item | status |
|---|---|
| B1 | ✓ closed. The floor is static and the probe is caught. Superseded by R4-B1, which concerns the price of `r`, not where the floor comes from |
| B2 | ✓ in all four places. `:17` is right and `:16` was the brief's error |
| C1 | ✓ "least"; the assumption is stated for the copy (its denial for `r` is R4-B1) |
| C2 | ✓ cycles, no `u`; the probe is undetermined |
| C3 | ✓ t = 125 s |
| m1–m6 | ✓. m6's clause is refined by C3 |

## Files

- **Reviewed:**
  - `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/specs/window_copy_r3.md`
  - `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/adr_0072_a2.md`
  - `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/docs/a2_prototypes/a64.py`
- **Evidence:**
  - `/home/francesco/projects/Aminds/logs/r0528_P1.log`, `/home/francesco/projects/Aminds/logs/r0532_A1.log`, `/home/francesco/projects/Aminds/logs/r0528_P2.log`
  - `/home/francesco/projects/Aminds/logs/r0532a2r2_instr_ctl.log`, `/home/francesco/projects/Aminds/logs/r0532a2r2_instr_cand.log`
  - `/home/francesco/projects/Aminds/releases/R0528_Presentation/docs/gate4_board_sitting.md`
  - `/home/francesco/projects/Aminds/releases/R0532_Window_Copy/specs/window_copy.md`
  - `/home/francesco/projects/Aminds/include/aminds/am_timing.h`, `/home/francesco/projects/Aminds/src/machine/am_timing.c`, `/home/francesco/projects/Aminds/src/machine/am_denise.c`, `/home/francesco/projects/Aminds/src/machine/am_bus.c`, `/home/francesco/projects/Aminds/include/aminds/am_chipset.h`
  - `/home/francesco/projects/Aminds/src/hal/rpi4/guest.c`, `/home/francesco/projects/Aminds/src/hal/rpi4/main.c`
  - `/home/francesco/projects/Aminds/tools/board_compare.sh`

Final approval of A2, and whether Gate 2 is re-attempted, rests with Francesco.
