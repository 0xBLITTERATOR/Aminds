# R0491 — DTP Research Release E: the HAL and the execution boundary

**OPENED 2026-09-23** under the Deterministic Temporal Parallelism research
track (`DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md` §4, letter E), after
R0490 froze. Research only: no `src/` change, no ADR touched, no board
step. Owner: the DTP track.

## Objective (brief §8, §17 E)

Does the HAL and the ARM64 execution architecture preserve, enable, limit
or obscure the temporal ownership A–D found in the machine model? Every
constraint classified historical / Aminds-architectural / execution (§8 G).

## Gate 0

The boundaries are R0485 E3's coarse exits; what this release adds is the
code-level enumeration of every HAL contact with its cadence, the board
cost of each from the committed R-PO ladder (R0467's capture), the
classification, and the execution facts that bound Class C/D (one core in
use; the join latency unmeasurable until an SMP Bring-Up release). No
instrument of its own: the figures are earlier captures cited by file and
line, and counts derivable from the code's constants and R0490's step
counts. Sources consulted at the line: `guest.c`, `main.c`, `am_fb_rpi4.c`,
`am_audio_rpi4.h`, `am_audio_rpi4.c`, `uart0.c`, `kbd_input.c`, `am_sd_rpi4.c`,
`am_storage_rpi4.c`, `am_storage_rpi4.h`, `boot.S`, `guest_image.h`, `guest_image_busy.h`,
`am_bus.c`, `am_chipset.c`, `am_machine.c`, `include/aminds/{am_bus.h,
am_timing.h, am_chipset.h, am_engine_profile.h}`; ADR-0034 D2/A1,
ADR-0037 D5, ADR-0044 D1/D2/D3/D5, ADR-0046 D2, ADR-0048, ADR-0052
D1/D2/A1, ADR-0054 D1, ADR-0056 C-AD1/D1/D2/D7/R-AD3, ADR-0057 D2/D6,
ADR-0059 D3/A2, ADR-0061 A1;
the execution document Sec. 5, 6, 6.1, 7, 10, 11, 13, 14, 18.2, 21.1, 23
and `:1819–1823`; R0485
E1–E5/§3/§4/§5/§6/§7.15–7.17; R0486 §2/§4/B1/B3/P1; R0487 §3/§4/§5.2–5.3/§8;
R0490 §3.5–3.6/§5/F-D1/F-D3/F-D4/F-D7. Model in
force: Fable, recorded.

## Gates 1–3 — the analysis

`docs/hal_execution_boundary.md`, revision 20 (revisions 1–17 failed
attempts 1–17; revision 18 PASS WITH CONDITIONS at attempt 18, applied as
revision 19; revision 19 PASS WITH CONDITIONS at the confirming attempt
19, applied as revision 20 — `docs/gate2_blind_review.md`).
Citation pass (DTP-3, DTP-6) over revision 20 — the list below is cumulative by revision; an
entry superseded by a later revision is struck there, not here —
every line re-read at HEAD on 2026-09-23: `boot.S:24–32`, `:88`;
`guest.c:340–345`, `:737`, `:826`, `:850–854`, `:915`, `:930`; `main.c:1014`,
`:1263`, `:1696–1701`, `:1952–1962`, `:2116`, `:2192`, `:2262–2266`;
`am_fb_rpi4.c:566`, `:604–610`; `am_audio_rpi4.h:55`, `:60–64`, `:78`;
`kbd_input.c:43–78`, `:109–115`; `uart0.c:83–100`; `am_bus.c:184–186`,
`:220–222`; `include/aminds/am_bus.h:524`, `:772`; `am_chipset.c:10293–10294`;
ADR-0034 `:131–133`; the execution document `:673`, `:713–720`,
`:1001–1007`, `:1619–1622`, `:1819–1823`; R0467's
`uart_rtf3_after.txt:211–226`; R0470 `:419`; R0486 `:55`; R0485 §4's loop
row and `:294`; `PLATFORM_INPUT_MILESTONE_STATE.md:211`, `:216`, `:217`;
the R0490 captures' line 2; added at revision 3: `main.c:505–551`, `:1136`,
`:1944`, `:2089–2090`, `:3353/3361/3381`; `am_bus.c:179–180`;
`am_chipset.c:9062`; `uart_rtf3_after.txt:25`, `:225`, `:226`; R0487
`:142–143`, `:170–171`, `:281–282`, `:448`; R0485 `:293–294`,
`host_profile_after_r0484.md:9–10`; R0486 `:54–55`, `:229–231`; R0490
`:718`, `:788–790`; ADR-0046 `:93–96`; ADR-0052 `:457–459` (`:452` cited at revision 3, dropped since); the
execution document `:661` (a blank line — superseded by `:662` at revision 4), `:965`; `R0440…/gate2_review_attempt2.md:678`; added at revision 4:
`am_machine.c:406`; `guest.c:336–345`, `:911–912`; `main.c:1140–1143` (the call itself `:1144`),
`:1832`, `:1936–1947`, `:2282`, `:3351–3352`; `am_bus.c:220–239`;
`uart_rtf3_after.txt:7–8` (superseded: the capture's "program" wording is corrected by the code, revision 8/15); ADR-0059 `:1346–1348`, `:1385–1386`; R0487
`:183–196`; R0490 `:704–709`, `:760`; R0485 `:507–508`; the execution
document `:662`; `PLATFORM_INPUT_MILESTONE_STATE.md:205`; added at
revision 5: `main.c:533`, `:1731`, `:2224–2225`; `am_bus.c:176–182`;
`uart0.c:85–86`; `uart_rtf3_after.txt:7–9`, `:200`; ADR-0052 `:460`; R0490
`:676`, `:748–749`, `:752–753`, `:763–764`; the execution document `:762`,
`:1417`; brief `:390`;
`docs/research/2026-09-21_performance_evaluation.md:27–28`; added at
revision 6: `R0463…/gate4_board/uart_boot2_attempt3_written.txt:70–78`;
`R0365…/gate2_review_pass1.md:34`; ADR-0034 `:83`; ADR-0044 `:58`, `:109`,
`:145`; `main.c:1136–1147`; R0490 `:676–679`; brief `:390–392`; added at
revision 7: `PLATFORM_INPUT_MILESTONE_STATE.md:243`; `main.c:223–229`,
`:562–563`, `:1077–1081`; `am_audio_rpi4.h:98–103`; `am_timing.h:176–177`;
`guest_image.h:18`, `guest_image_busy.h:18`; ADR-0034 `:72–75`, `:85–87`,
`:726–732`, `:957`; ADR-0052 `:56`, `:371`; R0490 `:52–53`;
`R0463…/uart_boot2_attempt3_written.txt:81`;
`R0484…/board_sitting_2026-09-22/capture1_workbench_keyboard.txt:7–8`;
added at revision 8: `main.c:562–564`, `:2961`, `:3194–3203`;
`guest.c:366`; `uart_rtf3_after.txt:88–92`; `capture1_workbench_keyboard.txt:3`;
`R0463…/uart_boot2_attempt3_written.txt:78`; added at revision 9:
`main.c:313–317`, `:2794`, `:2798`, `:2802–2806`, `:3450`;
`am_fb_rpi4.c:160–163`, `:180–181`, `:189–190`; `uart0.c:195–197`, `:219`;
`am_sd_rpi4.c:41–45`; `am_engine_profile.h:154–162`; `am_timing.h:113`;
`boot.S:88–90`; `R0466…/docs/evidence/uart_board_boot2.txt:115–116`; added at revision 10:
`guest.c:944–1010`; `main.c:1059–1060`, `:1274`, `:1354`, `:1399`, `:1621`,
`:1983`, `:2003`, `:2012–2014`, `:2783` (`:1354` cited at revision 10 for the write-through — wrong, struck at revision 12: it is the write-back's `ks_quiet`, `:1350–1360`, `:1591`; `am_storage_rpi4.c:892–907`); `am_storage_rpi4.h:40`; `am_chipset.c:9062`;
ADR-0057 `:269–271` (superseded at revision 11 by `:250–254`); ADR-0048 `:73`, `:79–80`; R0485 `:197`; R0490 `:51–53`;
`R0442…/docs/research_gate0.md:110`; added at revision 11: ADR-0057
`:250–254`; `am_bus.c:224`; added at revision 12: `am_chipset.c:9208`,
`am_chipset.h:1365`; `am_bus.c:176`, `:220`; added at revision 13: `am_chipset.c:9113`;
`main.c:1724–1725` (`uart0.c:213–214` listed here at revision 13 in
error — never cited by the analysis); added at revision 14:
`am_chipset.h:1360–1365`; `am_machine.c:203`; `main.c:1083–1090`, `:1127`; added at revision 15: `guest.c:316`, `:946`,
`:947–1010`; `am_chipset.c:1070`; `R0483…md:3`; added at revision 16: `main.c:1703`,
`:2644–2645`, `:2715–2719`, `:2919–2920`; `guest.c:827`, `:846–848`;
R0485 `:195`; `R0463…/uart_boot2_attempt3_written.txt:83–86`; the
execution document `:666`, `:670`, `:708`, `:1003`;
`research/RealTime_Fidelity_Recovery/PROMPT_2_Performance_Fidelity.md:151`;
`main.c:2285`, `:2955` (the guard span; omitted from this list at
revision 16); added at revision 17: `R0471…/docs/research_gate0.md:215–225`;
`R0490…/docs/chipdep_ks_boot.txt:89`; the execution document `:998–1005`; added at revision 18:
`uart_rtf3_after.txt:8–9`; `R0445…/docs/gate4_result.md:16`; added at
revision 19: `uart0.c:112–118`, `:174–183`; `main.c:188`, `:2785–2786`;
added at revision 20: `uart0.c:199`, `:210`, `:217`; `main.c:1119`, `:1144`,
`:1961`; R0485 `:293`.

## Gate 2 — blind review

`docs/gate2_blind_review.md`: attempt 1 FAIL on revision 1 (7 B / 10 C /
10 M, all applied); attempt 2 FAIL on revision 2 (4 B / 7 C / 13 M, all applied; DTP-7 and
DTP-8 entered in the track register); attempt 3 FAIL on revision 3 (3 B / 4 C / 12 M, all applied; DTP-7
extended with the STOP-loop cost; state file §4/§7 rows rewritten from
revision 4); attempt 4 FAIL on revision 4 (2 B / 5 C / 9 M, all applied; §3.8 added
for the second §8 E boundary; DTP-7 extended with the input-poll and
disk-change costs); attempt 5 FAIL on revision 5 (2 B / 4 C / 11 M, all applied — the PMU
figure's run had been attributed by me without a capture, a DTP-5
recurrence, now cited to the R0463 capture — attempt 6 then corrected the stage to
the R0375 stage, where the PMU block is actually printed; the 8.9 %
transfer reversed to "smaller share of speed, larger share of headroom");
attempt 6 FAIL on revision 6 (3 B / 3 C / 2 M, all applied — the
reciprocal re-anchored at the with-HAL 1.15× (≈ 8.3 % of speed, ≈ 41 % of
headroom); the PMU stage corrected a second time (R0375 stage, not R-PO:
DTP-5 again); the pointing family's field cadence is ratified by ADR-0034
A1 item 9, the keyboard alone is the coarsening); attempt 7 FAIL on revision 7 (3 B / 4 C / 4 M, all applied — the ladder's
guest is the 854-byte busy guest under R0375's method, not the R0375
program; the PMU prints in every image; §5's flip class aligned; the PMU
figure taken from the ladder's own sitting); attempt 8 FAIL on revision 8 (2 B / 4 C / 7 M, all applied — the wait
hook `hal_wait_cb` added as B8, a third site posting input into the
models with machine time stopped and the mechanism behind §3.6's drain
counters; the `l1d_refill` range swept properly, 149–746,825; the
reciprocal's anchor stated with its range); attempt 9 FAIL on revision 9 (2 B / 5 C / 8 M, all applied — B6 reads
machine state at the 5 s cadence (R0485 §4's own row, dropped by me);
the L2 figure's provenance swept to three statements plus ADR-0048's
VideoCore-pinned datasheet NOTE; the medium and shadow in shared state);
attempt 10 FAIL on revision 10 (1 B / 5 C / 2 M, all applied — §0/§5's
"crosses no HAL boundary" now carries §3.1's reset carve-out; the
`:1943` entry finally corrected in this document, third time recorded);
attempt 11 FAIL on revision 11 (2 B / 5 C / 3 M, all applied — the
writes-quiet predicate had been attributed to the write-through from a
reviewer's note without verification (DTP-5 again; it is the backstop's);
the register row carried the sentence attempt 10 had ruled blocking);
attempt 12 FAIL on revision 12 (1 B / 4 C / 4 M, all applied — §3.4's
"does not STOP" head clause, withdrawn in the register at attempt 11,
was still in the analysis); attempt 13 FAIL on revision 13 (3 B / 3 C / 3 M, all applied — "912 a
line" read from a buffer bound whose own comment says 908 (introduced by
the attempt-12 repair); §3.4 lacked the reset carve-out; the PMU boot
identification withdrawn, six readings share the figure: DTP-5 a third
time on that sentence); attempt 14 FAIL on revision 14 (2 B / 3 C / 4 M, all applied — the
reciprocal's residue is machine + the HAL work the ladder does not carry,
so the 10.4 points are a lower bound; R-PERF1's anchor predates R0483 and
includes a 24.4 ms console stop; B6 reads the PC too); attempt 15 FAIL on revision 15 (1 B / 2 C / 5 M, all applied — the
bring-up stages, HAL code that writes COLOR00 and elapses the machine
itself before any guest runs, added as B9: R0485 §4's own row, which this
release cites and had dropped); attempt 16 FAIL on revision 16 (1 B / 2 C / 5 M, all applied — the
28,300/s drain figure is R0471's from the R0446 busy guest, which its own
record excludes from the Kickstart stage; I had called it "the Kickstart
boot's"); attempt 17 FAIL on revision 17 (1 B / 2 C / 4 M, all applied — the
STOP-share withdrawal had not reached the DTP-7 row; R0471's 906,800
steps/s mixes the R0375 stage's step count with the busy guest's wall
time, flagged, the figure standing to 0.1 %); attempt 18 PASS WITH CONDITIONS on revision 18 (one factual error the
reviewer labelled blocking but did not fail on — the console ring named
the PL011 as its consumer; it is Core-0-private — plus one condition and
three minors, all applied as revision 19); attempt 19 run on revision 19
to confirm, because a "blocking" label stood in the passing report —
**PASS WITH CONDITIONS, nothing blocking** (2 C / 3 M: the §8 E boundary
is the keyboard's alone in every mention; the console ring's drain sites
named exactly; R-PERF1 tagged with its board environment; the 5.2 proxy
cited; the paced path's two extra calls named), applied as revision 20.

## Gate 5 — FROZEN 2026-09-23

Research release, no `src/` change (verified: `git diff 4fc07614^..HEAD
-- src` is empty), no ADR touched, no board step. What it establishes is
in `docs/hal_execution_boundary.md` §5; what it hands to F, G, H and I is
at its end. Nineteen blind attempts, seventeen FAIL. The headline
reversed at attempt 1 (the HAL preserves every ownership and limits
none — the line ceiling is the model's) and never moved again; what the
other sixteen failures corrected was the inventory (three boundaries
found by reviewers: the wait hook, the status line's reads, the bring-up
stages — two of them rows of R0485's own table this release cites), the
cost figures' provenance (the ladder's guest, environments and anchor;
the PMU figure's run, three times), and propagation — a repair applied
to one section or one document and not to its mirrors (§5 lagging §1;
the register rows lagging the analysis; the release document's citation
list lagging both). That last class is the method lesson recorded as
DTP-9 in the track state file. Two register items opened by this release
stand: DTP-7 (five unmade measurements, owners and triggers named) and
DTP-8 (the 64-clock cadence's classification decided against R0490's
wording).

## Status

**FROZEN 2026-09-23.** Next: Research Release F (the unified temporal
dependency graph).
