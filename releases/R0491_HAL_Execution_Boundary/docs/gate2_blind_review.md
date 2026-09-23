# R0491 — Gate 2 blind review of the HAL / execution-boundary analysis

Independent reviewers (Opus, read-only, adversarial), one fresh reviewer
per attempt, revision N at attempt N; every finding re-verified by the
session at the source before being applied. The brief tells the reviewer
that R0454 is FROZEN and MERGED (`PLATFORM_OUTPUT_MILESTONE_STATE.md:83`),
because three earlier reviewers reported it "parked" from a stale row.

## Attempt 1 — verdict FAIL (on revision 1; 7 blocking, 10 conditions, 10 minor)

### Blocking, all confirmed and applied in revision 2

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the release's one "LIMITS" verdict — the HAL ends Denise's run at the line — is wrong: `den_flush` runs at `hpos == 0` inside `am_chipset_tick` whether or not a sink is attached; the ceiling is the machine model's | `am_chipset.c:10293–10294`; the ladder's `+hook = none = 135` | §0 and §3.2 rewritten: PRESERVED, ceiling model-side (ADR-0037 D5, ADR-0054 D1), carried to F/G as such |
| B-2 | the per-line sink is ADR-0044 D1/D2, not D5 (D5 is the mapping of units to columns) | ADR-0044 | corrected in §1 |
| B-3 | the field hook was described as the only input path; `ks_drain` polls UART0 every 32 steps and writes the models' queues | `main.c:1952–1962`, `kbd_input.c:43–78`, `:109–115` | B4 row rewritten; the two grains of input (queue at the drain, seam at the field) stated |
| B-4 | ADR-0034 D2 ratifies scanline-boundary visibility; the image ticks the models per field — a coarsening the release did not disclose | ADR-0034 `:131–133`; R0470 I-KB2 `:419`; `main.c:1263` | §3.5 added, classified Aminds-architectural |
| B-5 | `gov_prime` and `ks_field` cited at stale lines (1003, 2181) | `main.c:1014`, `:2192` | corrected |
| B-6 | the "≤ 1.4 %" bound on Denise's line ceiling was derived from a figure (busy_real) that does not shrink with a longer run | R0486 `:55` | bound withdrawn; stated as a machine-model question for F/G |
| B-7 | the D form as revision 1 shaped it (Core 0 joins the worker at the flush clock) contradicts the execution document's Sec. 6.1 "Core 0 never waits for a worker"; Sec. 10's scanline boundary tension unnamed | exec doc `:713–720`, `:1001–1007` | §4.3 rewritten as compute-or-adopt; both tensions named and handed to G/I |

### Conditions, all applied

C-1 the R0467 capture is dated 2026-09-17 (not "2026-09-19") — corrected
with the line range `:211–226`. C-2 the throttle wait is 123 → 100 (23
points), not 126 → 100. C-3 the storage stops: first commits 156–218 ms /
333 ms worst, later commits 2.7–4.1 ms — cited from the state file
`:211`, `:216`, `:217` instead of paraphrased. C-4 `TARGET_FILL` 2,304 is the
WHOLE output queue (ring + queued segments), and `drain` copies ring → DMA
segments — the audio row and §3.3 rewritten. C-5 "≈ 41 ms of slack" needs
the premise that nothing in the machine reads the mixed sample — stated,
and the slack named OUTPUT slack with no production slack at the sample.
C-6 the status line makes one mailbox round-trip per print
(`main.c:1696–1701`) and is ≈ 378 + 70 characters — B6 row rewritten.
C-7 the disk-select swap and the ADF read side were missing — B3/B7 rows
and the note under the table. C-8 `on_frame` at the wrap (`am_bus.c:184–186`)
is a boundary even though the shipped sink's is a no-op — B1′ row added.
C-9 ADR-0034 D2 is the input rule to cite, not D3 alone. C-10 [C]/[D] tags
were inflated on sentences that were inferences — retagged; [I] used for
the probe-needs-no-vectors inference.

### Minor, all applied

M-1 `boot.S:24–32` (not 24–31). M-2 R0485 §5's phrase is "decouple machine
time from wall time"; the loop row is §4's. M-3 the captures' `steps` are
per 1,000 frames — heavy 5,318 and KS screen 67,611 a frame given as
per-frame means with the capture line cited. M-4 R0486's input writes are
2.0–7.1 a frame on the demo (not "≈ 2"). M-5 1,280 stores a window line
with LACE clear, 640 woven — both stated. M-6 "Kickstart screen", not
"Workbench screen", for `chipdep_ks_screen`. M-7 the DMA → PWM path is
ADR-0056 D1/D2, not D4. M-8 "inside the exclusions" → the exclusion cited
(state file §5, brief §21). M-9 `am_bus.c:220–222` for the sample predicate.
M-10 the SMP measurement's minimum was overstated (a probe needs no vector
table) — restated as an [I] with the boot-path change as the real minimum.

Revision 2 committed for attempt 2.

## Attempt 2 — verdict FAIL (on revision 2; 4 blocking, 7 conditions, 13 minor; all attempt-1 repairs confirmed landed)

### Blocking, all confirmed and applied in revision 3

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "drive tick live and a diskette in DF0" misstates the ladder's environment: the thermal-matched rows run with no medium (`:25` "this image has no diskette"); only the three `+pacing` runs insert the zero-filled medium; and R0467's "after" image has the event-scheduled drive (ADR-0061 A1), not a tick | `uart_rtf3_after.txt:25`, `main.c:3353/3361/3381`, `:505–551` | §2 states the two environments; figures unchanged |
| B-2 | "the CPU's boundary is the instruction (R0487 §3)" — R0487 says the next colour clock after each bus cycle; unobservable only between two bus cycles | R0487 `:142–143`, `:170–171` | §3.4 corrected |
| B-3 | the PMU figure (ipc 1.90, zero L1 misses) is the BOARD's, attributed to the host; tag [D, C] on an [M] figure | R0485 `:293–294`, `host_profile_after_r0484.md:9–10` | §4.4 corrected and retagged |
| B-4 | "R0490 D2" / "D1–D3" do not exist (R0490's findings are F-D1..F-D7; F-D2 is the beam race) | `chipset_temporal_analysis.md:916–965`, `:718` | cited §3.5 / F-D4 / `:718`; Reads line corrected |

### Conditions, all applied

C-1 the 12-point figure is the R-PO stage of the standard image — no input,
disk, status line or stop points — stated in §0, §2, §5. C-2 "566 a field"
contradicted B5's step counts: given as `steps/32` (≈ 166 heavy, ≈ 2,113 KS
screen) with `main.c:1943`'s 566 attributed to the R0474-era boot. C-3 the
150 µs clean is A1.3(ii)'s BUDGET under the option not chosen
(`0052:452`, `:457–459`), not a measurement — relabelled. C-4 the 64-clock
cadence: R0490 `:788–790` says historical, ADR-0046 D2 says Aminds's
choice — decided for ADR-0046, recorded as DTP-8 in the track register.
C-5 "no §8 E boundary" contradicted §3.5 — input's per-field visibility IS
one, carved out in §0 and §5. C-6 R0487's three hand-offs (`:448`,
`:281–282`) undischarged — §3.4 records them; the unmade measurement is
DTP-7 in the register with owner and trigger. C-7 the throttle wait calls
`am_audio_rpi4_drain` every iteration (`main.c:1136`) — row B3′ added; the
"nothing finer" sentences qualified to "while machine time advances".

### Minor, all applied

M-1 pacing line `:225`, overhead `:226`. M-2 "seven boundaries" → nine
(with B1′ and B3′). M-3 the trace hook is attached by the machine tests,
the bench and the R0487/R0490 tools, not R0490's alone. M-4 the L2 size is
stated once (`R0440…/gate2_review_attempt2.md:678`, 1 MB) — quoted with
that provenance. M-5 the frontier figures are R0486 §4's table
(`:229–231`). M-6 R0486 `:54–55`. M-7 `gov_prime` re-anchors only after a
stop ≥ a field (`main.c:2089–2090`). M-8 B1/B1′ sit under
`am_chipset_display_line(...) == AM_OK && line.units > 0u`
(`am_bus.c:179–180`) — stated; `den_units` increments every clock
(`am_chipset.c:9062`), so every line publishes. M-9 §0 said "the ring"
for the whole output queue — aligned. M-10 Sec. 6 forbids advancing
machine TIME (`:661`). M-11 the event-boundary clause is `:965`. M-12
I-KB2 is the keyboard's; the pointing model is R0471's on the same hook.
M-13 B5's site is the loop body from `guest.c:826`, reads at `:826`,
`:827`, `:846–848`, `:850`, `:915`.

Revision 3 committed for attempt 3.

## Attempt 3 — verdict FAIL (on revision 3; 3 blocking, 4 conditions, 12 minor; attempt-2 repairs confirmed except C-4/C-1 below)

### Blocking, all confirmed and applied in revision 4

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "nothing crosses at a finer grain than the 32-step drain" is false outward: B2 (64 clocks) and B1 (227) are finer than 32 steps (≈ 426 clocks on the demo) | the document's own rows | restricted to the inward direction, the drain's grain given in clocks per workload |
| B-2 | "the STOP loop is machine-internal" is false: under STOP `am_machine_step` is one clock and the loop is `guest.c:825`'s — B5's reads run per clock, the drain per 32 clocks | `am_machine.c:406`, R0487 `:183–185`, `guest.c:825`, `:911–912` | §3.4 costs the HAL loop at the STOP cadence; the HAL-side measurement recorded as unmade in DTP-7 with owner and trigger |
| B-3 | the track state's §4 and §7 rows still carried revision 1's reversed conclusions ("capped at the line by the per-line sink", "≤ 1.4 %", "enabled by the ring", "nothing finer") | `DETERMINISTIC_TEMPORAL_PARALLELISM_STATE.md:82`, `:118` | both rows rewritten from revision 4 |

### Conditions, all applied

C-1 the governor's 3 does not straddle the environments: `busy+output`
and `capacity` are both medium-inserted (`main.c:3351–3352`; the capture
subtracts them at `:226`) — corrected; the coincidence of the two 126s
noted. C-2 B7 "on the storage's schedule" contradicts ADR-0059 A2
("WRITE-THROUGH REPLACES THE SCHEDULE", `:1346–1348`) and `main.c:2282`
(`ks_write_through` last in `ks_field`) — row rewritten. C-3 the 8.9 %
figure's guest is the frozen R0375 program (`uart_rtf3_after.txt:7–8`),
not Amiga software, and the ratio does not carry to the real workload
(R-PERF1, state file `:205`) — named in §0, §2, §5. C-4 R0490 `:718` does
not carry "Class B"; `:709` does — corrected (the attempt-2 B-4 repair had
landed on the wrong line).

### Minor, all applied

M-1 `main.c:1944` ("28,300 … 566 per field"). M-2 `:1136–1144`, the call
at `:1144`. M-3 `am_fb_rpi4_query_health` at `:1832`. M-4 exec doc `:662`.
M-5 the 156–218 ms commits are the `r0484-bench` sitting's (`:217`), the
333 ms R0482's (`:211`). M-6 "of one size" contradicted 6/3/3 — the draw is
twice each of the others. M-7 R0490 §3.6 item 4 is a CPU read of
AUDxPT/AUDxDAT (`:760`); the premise restated on the mixed pair being no
machine register (`am_bus.c:220–243`). M-8 R0485 E3 names three exits
(`:507–508`); the drain and the throttle wait are this release's additions.
M-9 the FIFO is 64 words ≈ 577 µs on the DMA path (`main.c:1140–1143`).
M-10 the hand-off inputs are R0490 `:704–708`'s; R0486 P1 is the exactness
rule. M-11 the release document's Gate 0 list aligned (ADR-0044 D1/D2,
ADR-0056 D1/D2, ADR-0034 D2). M-12 `DRAIN_EVERY` is the audio producer's
(`guest.c:336–345`); R0474 composed the poll onto it (`main.c:1936–1947`).

Revision 4 committed for attempt 4.

## Attempt 4 — verdict FAIL (on revision 4; 2 blocking, 5 conditions, 9 minor; all attempt-3 repairs confirmed landed)

### Blocking, both confirmed and applied in revision 5

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "none of the blitter's eight flush events is a HAL boundary" — item 8, chipset reset, is reachable from `ks_field`'s /KBRST reset (B3) | `main.c:2224–2225`, R0490 `:676`, `:763–764` | §3.1, §3.3, §3.7 carve the reset out; the verdict stands with the reason stated |
| B-2 | §8 E closed with a universal negative while the release's own measurement — the sinks called synchronously inside `enter_one_cck`, 6 + 3 + 3 points — is presentation work serialised into machine time, which the historical machine does not require | `am_bus.c:176–182`, `:220–239`, brief `:390`, exec doc Sec. 7 `:762`, Sec. 18.2 `:1417` | §3.8 added: an execution constraint, documented separately, cost measured, owner named; §0 and §5 name two §8 E boundaries |

### Conditions, all applied

C-1 "no production slack at all" contradicted R0490 `:748–749` (64 clocks
of slack for the sample) — "no slack beyond the sample clock". C-2 §0's
"four cadences" omitted B5's per-step reads — "crosses at four, reads at a
fifth". C-3 "those are costed in §2" — only B6/B7 are; the input poll's
and disk change's HAL-side costs are unmeasured, entered in DTP-7. C-4
"the boundary's own cost is nil" overstated an integer reading —
"below the ±1-point resolution (ADR-0052 `:460`)"; the classification
bullet rests on the bound. C-5 B1′ and B3′ were unclassified — bullets
added, §5 extended.

### Minor, all applied

M-1 `uart_rtf3_after.txt:7–9` for the guest's identity, state file `:205`
for "a timed guest loop in RAM". M-2 §3.6's 2.7–4.1 ms are the
`r0484-bench` captures' (`:217`). M-3 "the R0375 guest does not STOP" —
derived from `:200`'s 5.01 clocks a step [D]. M-4 R0490's RAW/WAR absence
is "in any window" — a measured absence. M-5 `am_bus.c:220–239`. M-6 the
Reads line and the release document's Gate 0 list aligned to the body
(ADR-0033 dropped from the Reads line; ADR-0037/0054/0061, ADR-0044 D3,
ADR-0056 D7/R-AD3, R0485 §6, Sec. 7/18.2/23 added). M-7 the PMU run named
(the demo boot under Kickstart 1.3, `2026-09-21_performance_evaluation.md:27–28`).
M-8 the status line's "≈ 70 more" uncited — tagged [E] with the `aw:`
site. M-9 "no disk path" → "no card storage path" (`main.c:533`; the drive
model is present in every row).

Revision 5 committed for attempt 5.

## Attempt 5 — verdict FAIL (on revision 5; 2 blocking, 4 conditions, 11 minor; attempt-4 repairs confirmed except C-4's §0/§3.2 half)

### Blocking, both confirmed and applied in revision 6

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the PMU figure's run ("the demo boot under Kickstart 1.3") was attributed by the session without a capture naming it — the evaluation `:27–28` names no run; every capture reading `ipc_x100=190` is the R-PO stage of the standard image (R0375 guest) | `R0463…/uart_boot2_attempt3_written.txt:70–78`; `2026-09-21_performance_evaluation.md:27–28` | the capture cited with its date; the transfer tagged [I]; a DTP-5 recurrence, recorded — and the stage named in that repair (R-PO) was itself wrong: attempt 6 B-2 |
| B-2 | "a larger share on the real workload" is backwards: with capacity = speed × 100 and a HAL cost fixed per Amiga-second, a slower base loses a SMALLER share of speed (≈ 8.2 % at 1.15× vs 8.9 %) though a larger share of headroom (≈ 44 % vs 34 %) | the ladder's own reciprocals | §0 and §3.8 corrected with the arithmetic shown, tagged [I] |

### Conditions, all applied

C-1 "costs nothing" survived in §0 and §3.2 against the §1/§2 wording —
aligned to "below the ±1-point resolution". C-2 B1′'s boundary is ADR-0044
D1/D2's (`:58`, `:109`), D3 is the no-op sink (`:145`). C-3 the L2 size is
stated twice (R0440, R0365 review artefacts). C-4 "zero L1 misses" is a
rounded rate: `l1i_refill=320`, `l1d_refill=157` over 53.5 G instructions.

### Minor, all applied

M-1 brief `:390–392`. M-2 R0490 `:676–679`. M-3 "five" dropped. M-4
ADR-0034 Context `:83` / D3 item 2 for the clock-master. M-5 the polling
loop is `main.c:1136–1147`, D1 the pacing law. M-6/M-7 the release
document's source list and the Reads line aligned (ADR-0033 dropped;
`am_bus.c`, `am_chipset.c`, `am_machine.c`, `kbd_input.c`, `am_bus.h`,
R0487 added). M-8 "R0486's finding B3". M-9 [C] for one core, [I] for the
unmeasurability. M-10 5.01 clocks a step is a bound on the STOP fraction,
not zero. M-11 the [E] tag dropped from B6's unmeasured length.

Revision 6 committed for attempt 6.

## Attempt 6 — verdict FAIL (on revision 6; 3 blocking, 3 conditions, 2 minor; attempt-5 repairs confirmed except B-1's stage)

### Blocking, all confirmed and applied in revision 7

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the reciprocal anchored R-PERF1's 1.15× as a machine-only base and added the pacing again: 1.15× is UNPACED (the throttle wait broke, `:243`) but the governor's per-field work ran — the `+pacing(capacity)` rung (`main.c:1077–1081`) — so it is a with-HAL reading; the derived 112.5 sat below the measured 115 | state file `:205`, `:243`; `main.c:1077–1081`, `:1114–1136` | machine alone ≈ 125.4, HAL ≈ 10.4 points ≈ 8.3 % of speed, ≈ 41 % of headroom; "unpaced" restored; §3.8 and the state row propagated |
| B-2 | the PMU block is printed after the R0375 STAGE (547-byte guest, no sink; ADR-0057 D2, `main.c:562–563`), not the R-PO ladder (854-byte busy guest, no PMU); "Kickstart-stage captures read 191–204" false — every boot prints one PMU block and it covers the R0375 run | `uart_boot2_attempt3_written.txt:70–81`; `guest_image.h:18`, `guest_image_busy.h:18` | §4.4 rewritten; [I] re-scoped to two transfers; release doc and this log corrected — a second DTP-5 recurrence on the same figure |
| B-3 | the per-field visibility was called an undisclosed coarsening for both input families; ADR-0034 A1 item 9 (ratified 2026-09-19) ratifies the field cadence for the pointing family | `0034:726–732`, `:957` | keyboard alone is the coarsening (I-KB2); the pointing family's grain is ratified; §0, §1, §3.5, §5, Reads line, state row |

### Conditions, all applied

C-1 "the D8 windows record the consequence" unsupported: the `r0484-bench`
captures read `fifo_empty_drains=0 max_drain_gap_us=1397` across the long
stops (`capture1_workbench_keyboard.txt:7–8`) — restated as [D, unmeasured]
and entered in DTP-7. C-2 B3's flip grain is Aminds-architectural (ADR-0052
D2 `:56`, A1.1 `:371`, a Platform Output convention), not historical — the
Amiga publishes no field. C-3 ADR-0034 `:83` is rejected Alternative A's
RP2040, D3 item 2 is the SP interrupt — re-cited to `:85–87` and `:72–75`.

### Minor, all applied

M-1 the disk and serial port (R0490 `:52–53`, Class B) dispositioned in
§3.7 (no HAL consumer of serial, `main.c:223–229`; the disk crosses at B7).
M-2 312 lines / 1,106.6 samples a frame are the LACE-clear figures; the
long field has 313 (`am_timing.h:176–177`).

Revision 7 committed for attempt 7.

## Attempt 7 — verdict FAIL (on revision 7; 3 blocking, 4 conditions, 4 minor; attempt-6 repairs confirmed, arithmetic recomputed exactly)

### Blocking, all confirmed and applied in revision 8

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "the PMU (the research image only)" false — every image prints the PMU block after the R0375 stage (ADR-0057 D2) | `main.c:562–564`, `:2549`, `:2556` unguarded | sentence rewritten; the per-engine profiler (`AM_ENGINE_PROFILE`, `:2392–2404`) named as the research-only instrument |
| B-2 | §5 still said "the field historical for the flip" after attempt 6 C-2 was applied in §1 only | §1 vs §5 | §5 aligned |
| B-3 | the ladder's guest was called "the frozen R0375 program"; it is `k_guest_image_busy` (854 bytes) run under R0375's METHOD — the R0375 stage runs the 547-byte `k_guest_image`; the capture's own `:7–9` prose is loose | `guest_image.h:18`, `guest_image_busy.h:18`, `guest.c:139/366/481`, `main.c:2961` | §0, §2, §3.4, §3.8, §5 and the state row corrected |

### Conditions, all applied

C-1 "191–204" — the record's R0375-stage `ipc_x100` readings span 190–204
(the reviewer's own sweep missed the `.log` captures carrying 191 and 204;
the session re-swept: 190 ×6, 191 ×4, 192 ×2, 195, 196, 198, 200, 203 ×4,
204) — stated as 190–204 with `l1d_refill` 157–4,310. C-2 the PMU figure
now taken from the ladder's own sitting (`uart_rtf3_after.txt:88–92`,
`ipc_x100=203`, `l1d_refill=4310`), the R0463 boot's 190 named as the
evaluation's source. C-3 storage classified twice — split: the
write-through's cadence Aminds-architectural (ADR-0059 A2), the stop's
duration execution; §1, §3.6, §5 aligned. C-4 the drain counters cover the
`r0484-bench` capture's 157–175 ms stops only; the R0482 sitting's 333 ms
stop carries none — stated, DTP-7 row corrected.

### Minor, all applied

M-1 the title block's revision number. M-2 §5's 12 points split 9 inside
the clock + 3 after the step. M-3 the no-medium rows supported by
`main.c:3194–3203` (no drain callback / `audio_drain_cb`), `:25` as
corroboration. M-4 the release document's `am_bus.c:220–243` → `:220–239`.

Revision 8 committed for attempt 8.

## Attempt 8 — verdict FAIL (on revision 8; 2 blocking, 4 conditions, 7 minor; attempt-7 repairs confirmed, arithmetic recomputed)

### Blocking, both confirmed and applied in revision 9

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the inventory omitted `hal_wait_cb` — audio producer + `kbd_input_poll` — installed on the framebuffer, console and card waits in every image: a third site posting input into the models, with machine time stopped, and the unnamed mechanism behind §3.6's `max_drain_gap_us=1397` across a 175 ms stop | `main.c:313–317`, `:2794`, `:2798`, `:2806`, `:2802–2805`; `am_fb_rpi4.c:160–163`, `:180–181`, `:189–190`; `uart0.c:195–197`, `:219`; `am_sd_rpi4.c:41–45` | row B8 added and classified (execution); "two grains" → three; §0, §3.5, §3.6, §5 and the state row propagated |
| B-2 | "`l1d_refill` 157–4,310" false: the record spans 149–746,825 (R0466 boot 2 prints `l1d_miss_per_1k_x100=2`) | a full sweep of `releases/**/*.txt,*.log` | range and outlier stated; the per-1,000 rate shown to round to zero even there (0.021) |

### Conditions, all applied

C-1 the reciprocal was silently anchored at the run's minimum 115 — the
series (126, 124 ×5, 115, 117, 116, 123, 124, 123) stated and both ends
computed: ≈ 8.3–9.1 % of speed, ≈ 33–41 % of headroom. C-2 DTP-7's "the
ladder's R0375 guest" → "busy guest". C-3 "Two crossings" → "One crossing".
C-4 B7's classification bullet now carries the cadence/duration split.

### Minor, all applied

M-1 the profiler cited to its stage (`main.c:3450`) and macros
(`am_engine_profile.h:154–162`), not `put_milli`. M-2 the "every image"
clause is at `main.c:564`, inside the cited `:562–564` — kept. M-3 the 312
is `am_timing.h:113`, the 313 `:176–177`. M-4 the serial assert is `:229`
alone. M-5 the release document's `:1943` → `:1944`. M-6 `boot.S:88–90`.
M-7 ADR-0034 D3 and ADR-0052 D3 dropped from the Reads line and the release
document.

Revision 9 committed for attempt 9.

## Attempt 9 — verdict FAIL (on revision 9; 2 blocking, 5 conditions, 8 minor; attempt-8 repairs confirmed, arithmetic recomputed, the ten-boundary call set independently re-derived)

### Blocking, both confirmed and applied in revision 10

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | B6 reads machine state every 5 s (PC, DMACON, BPLCON0, COLOR00, disk counters, drive state) — R0485 §4's own status-line row, which this release cites and then dropped; the row said "platform only" and §0 counted the cadences without it | `guest.c:944–1010`; R0485 `:197` | B6's payload and direction rewritten; §0 "reads it at two more"; B3/B7's small reads named (M-8) |
| B-2 | "L2 stated twice, both review artefacts, never from a datasheet" — a third statement is a Gate 0 record (`R0442…/research_gate0.md:110`) and ADR-0048 `:73` quotes the datasheet's NOTE, pinned to the VideoCore (`:79–80`) | a `*.md` sweep | restated with all four and their kinds |

### Conditions, all applied

C-1 the audio's 3 points are B2's tap plus B4's producer, undecomposed —
§3.8 and §5 no longer charge all of it to in-clock work. C-2 the diskette
medium and its shadow (901,120 bytes each) added to shared state. C-3
R0490 `:51–53` names three coarse Class B participants (CIAs, disk,
serial) — the CIAs dispositioned. C-4 the Reads line and the release
document's source list gained `am_sd_rpi4.c`, `am_storage_rpi4.h`,
`am_timing.h`, `am_engine_profile.h`, `guest_image*.h`. C-5 §3.8's
one-directional headroom claim carries §0's range.

### Minor, all applied

M-1 the release document's `:1943` → `:1944` (missed at attempt 7 — a
DTP-5 recurrence in the release document). M-2 `:77–78`. M-3 R0487's
hand-over is §8 row 14. M-4 "every image" is ADR-0057 D6 item 5
(`:269–271`), D2 the instrument. M-5 B8 installed when the PWM init
succeeded (`:2783`). M-6 `am_audio_rpi4.h:98` and `:103`. M-7 blanking
lines publish because `den_units` counts every clock (`am_chipset.c:9062`).
M-8 `gov_present_gated` reads `lace`/`lof` (`:1059–1060`), the
write-through reads `timing.frame` and the quiet predicate (`:2013`, `:1354`).

Revision 10 committed for attempt 10.

## Attempt 10 — verdict FAIL (on revision 10; 1 blocking, 5 conditions, 2 minor; all attempt-9 repairs confirmed, arithmetic and sweeps reproduced)

### Blocking, confirmed and applied in revision 11

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §0 and §5 said the blitter's run "crosses no HAL boundary — its flush set is machine-internal", contradicting §3.1's reset carve-out (and the state row — which, attempt 11 found, did NOT have it right either) | `main.c:2224–2225`, R0490 `:676–679` | both sentences carry the carve-out |

### Conditions, all applied

C-1 §3.7's "CIAs touched only through the seams" omitted B5's per-step
PA1 read (`guest.c:915`). C-2 §3.8's "about the same at its maximum"
named no comparator — the busy guest's 34 % stated. C-3 the release
document's `:1943` — recorded as repaired at attempts 7 and 9, never
actually changed in that file — now `:1944` (verified by grep after the
edit); the stale `:2392–2404` entry struck. C-4 ADR-0048, ADR-0057 and
`am_audio_rpi4.c` added to both source lists. C-5 "every image prints
the PMU" is ADR-0057 D6 item 0 (`:250–254`), not item 5; the placement is
`main.c:562–564` alone.

### Minor, all applied

M-1 the I-KB2 quotation restored to the source's order. M-2 §3.3's RAW/WAR
sentence re-scoped as corroboration for the DMA-side data; the structural
argument (one caller of `am_chipset_audio_output`, `am_bus.c:224`) made
the load-bearing one.

Revision 11 committed for attempt 11.

## Attempt 11 — verdict FAIL (on revision 11; 2 blocking, 5 conditions, 3 minor; attempt-10 repairs confirmed in the analysis)

### Blocking, both confirmed and applied in revision 12

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | B7's row said the write-through reads `am_machine_disk_writes_quiet` (`main.c:1354`) — it does not: `ks_write_through` decides on `generation` and the retry's frame test (`:2003`, `:2012–2014`); the quiet predicate is `ks_quiet`, the periodic write-back backstop's (`:1350–1360`, `:1591`; `am_storage_rpi4.c:892–907`). Adopted from attempt 9's M-8 without verification — DTP-5 | `main.c:1350–1360`, `:1591`, `:2003`, `:2012–2014`; `am_storage_rpi4.c:892–907` | row corrected; the release document's citation entry struck with the reason |
| B-2 | the register's R0491 row still said "crosses no HAL boundary" bare — the sentence attempt 10 ruled blocking; the attempt-10 log entry wrongly said the row "had it right" | state file `:118` | row and log corrected |

### Conditions, all applied

C-1 §0's "two HAL-loop hooks" → three (drain, throttle-wait producer, wait
hook) plus the stop points. C-2 §0's 6 + 3 now carries the audio's
tap-plus-producer caveat. C-3 §5's "model-side" restricted to the line;
the wrap and the sample are sink-gated (`am_bus.c:176`, `:220`). C-4
DTP-7's "does not STOP" → "STOP steps are a minority, not shown to be
none". C-5 "no input path" qualified: the wait hook's poll runs inside the
pacing rung's mailbox/clean waits.

### Minor, all applied

M-1 `den_units` counts hires periods, four a clock (`am_chipset.h:1365`,
`am_chipset.c:9208`). M-2 the release document's citation list declared
cumulative by revision, superseded entries annotated. M-3 "the pacing
stage's three runs".

Revision 12 committed for attempt 12.

## Attempt 12 — verdict FAIL (on revision 12; 1 blocking, 4 conditions, 4 minor; attempt-11 blocking repairs confirmed, arithmetic and sweeps reproduced)

### Blocking, confirmed and applied in revision 13

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | §3.4's head clause "which does not STOP" survived the attempt-11 C-4 repair, which was applied to the register only | `uart_rtf3_after.txt:200`, `am_machine.c:406` | clause rewritten as the bound |

### Conditions, all applied

C-1 "four a clock" cited to `am_chipset.c:9113` and `am_chipset.h:1365`.
C-2 `am_storage_rpi4.c` in both source lists. C-3 `am_chipset.h` in both.
C-4 §0's "costed on the board" qualified per item.

### Minor, all applied

M-1 `uart0.c:219` is the flush, `:195–197` the stall. M-2 R0489's own
disclosure of the `aw:` block's ≈ 70 characters (`main.c:1724–1725`). M-3
§5's audio item points at §3.3's reset carve-out. M-4 the two un-struck
supersessions annotated.

Revision 13 committed for attempt 13.

## Attempt 13 — verdict FAIL (on revision 13; 3 blocking, 3 conditions, 3 minor; attempt-12 repairs confirmed)

### Blocking, all confirmed and applied in revision 14

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "912 a line" — `AM_CHIPSET_DEN_LINE_PERIODS` is a BOUND; a PAL line publishes 908 (227 × 4), as the header's own comment says. Introduced at revision 13 by the attempt-12 C-1 repair | `am_chipset.h:1360–1365`, `am_fb_rpi4.c:616` | corrected |
| B-2 | §3.4 and §5 said B5 is the CPU's only HAL contact / "never writes it" — the /KBRST reset re-enters the CPU (`am_machine_reset` → `am_cpu_reset`) | `main.c:2224–2225`, `am_machine.c:203` | carve-out added to §3.4 and §5 |
| B-3 | "that reading is the R0463 boot of 2026-09-16" — six R0375-stage readings print `ipc_x100=190` with both miss fields 0; the evaluation names none. Third DTP-5 recurrence on this one sentence | a full sweep | identification withdrawn, candidate set stated [I] |

### Conditions, all applied

C-1 the `+pacing(capacity)` rung runs `gov_field_measure` (deadline +
present), not B3 — labelled "B3's governor half"; §0's "exactly" softened
(the LEAD read is Kickstart-only, `:1127`). C-2 "1,280 stores" on each of
the 256 window lines. C-3 §0's "does not carry" → "may not be assumed to
carry — re-derived below".

### Minor, all applied

M-1 `uart0.c:213–214` struck from the release document's list (never
cited). M-2 §0's wait-hook enumeration gained the clean. M-3 the table's
rows reordered B1, B1′, B2, B3, B3′, B4–B8.

Revision 14 committed for attempt 14.

## Attempt 14 — verdict FAIL (on revision 14; 2 blocking, 3 conditions, 4 minor; attempt-13 repairs confirmed, sweeps and arithmetic reproduced)

### Blocking, both confirmed and applied in revision 15

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the reciprocal removed only the ladder's two deltas from a full-Kickstart base, then called the residue "the machine alone" and the 10.4 points "the HAL" — the base also carries B4's poll, B6, B7, B8 (DTP-7's unmeasured items) and, being the R0475 sitting of 2026-09-20, the pre-R0483 24.4 ms console stop | state file `:205`, `:243`; `R0483…md:3` | relabelled: machine + uncarried HAL work; 10.4 a LOWER BOUND; the pre-R0483 stop disclosed; §3.8 and the state row propagated |
| B-2 | "B5 is its only HAL contact" — B6 reads `cpu.pc` every 5 s | `guest.c:946` | §3.4 heading and body |

### Conditions, all applied

C-1 §3.7 gained B6's read-only reads of DMACON, BPLCON0, COLOR00, the
disk counters and the drive state, with the struct-read vs
`am_chipset_custom_read` distinction that keeps them off flush item 3.
C-2 "finest PUBLISHED grain" vs "finest outward READ" (B5 under STOP).
C-3 the capture's "same frozen R0375 program" header noted as prose the
code corrects (`guest.c:316`).

### Minor, all applied

M-1 revision 13 added to the header narrative. M-2/M-3 `main.c:562–563`
and `uart_rtf3_after.txt:7–8/7–9` annotated as superseded. M-4 §3.5
tagged [D, C].

Revision 15 committed for attempt 15.

## Attempt 15 — verdict FAIL (on revision 15; 1 blocking, 2 conditions, 5 minor; attempt-14 repairs confirmed, arithmetic reproduced)

### Blocking, confirmed and applied in revision 16

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | the enumeration omitted the bring-up stages: HAL code writing COLOR00 through the real decode once per line and elapsing the machine itself (1 CCK; 64 CCK in the audio stage), in every image before the guest runs — R0485 §4's own row (`:195`), cited by this release and dropped | `main.c:2644–2645`, `:2715–2719`, `:2919–2920`; no `AMINDS_KICKSTART` guard `:2285–2955`; `R0463…:83–86` | row B9 added and classified (execution, bring-up only); §0 and §1 scoped "while a guest runs"; "three grains" → four; §5 eleven boundaries; the state row |

### Conditions, both applied

C-1 §3.7's "likewise" reworded. C-2 the "conservative anchor" clause
states its direction (each end chosen where the HAL's share is larger).

### Minor, all applied

M-1 §3.6: the hold path is the consequence of the ring emptying, not an
alternative; `underruns` is not on the status line. M-2 0.6 → 0.65. M-3
Sec. 6 quoted for the authority rule (`:666`, `:670`, `:708`), Sec. 10
(`:1003`) for Core 0 as consumer. M-4 the release document's `:661`,
`:1140–1144` annotated; `guest.c:827`, `:846–848` listed. M-5 the fourth
L2 hit dispositioned (no size stated).

Revision 16 committed for attempt 16.

## Attempt 16 — verdict FAIL (on revision 16; 1 blocking, 2 conditions, 5 minor; attempt-15 repairs confirmed; the inventory cross-checked against R0485 §4 — every HAL-side row accounted for)

### Blocking, confirmed and applied in revision 17

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | "28,300/s … the R0474-era figure for the Kickstart boot" — the figure is R0471's Gate 0 from R0446's timed busy guest, which that record excludes from the Kickstart stage in as many words; the Kickstart boot's own rate is ≈ 1,705 a field (`chipdep_ks_boot.txt:89`) | `R0471…/research_gate0.md:215–225`; `chipdep_ks_boot.txt:89` | re-attributed, the boot's rate given |

### Conditions, both applied

C-1 "a minority" was not derived from a 5.01 mean — restated as "not all,
not shown to be none", share tagged [I]. C-2 exec doc `:1003` is the
proposed external-event queue's consumer; the crossing rule is `:965`.

### Minor, all applied

M-1 `main.c:2285`, `:2955` listed. M-2 the throttle wait is B3′. M-3 the
§3.3 parenthesis balanced. M-4 the B9 row cites the call (`:2715–2716`)
and the comment separately. M-5 §0's four cadences vs §1's four inward
grains distinguished.

Revision 17 committed for attempt 17.

## Attempt 17 — verdict FAIL (on revision 17; 1 blocking, 2 conditions, 4 minor; attempt-16 repairs confirmed in the analysis)

### Blocking, confirmed and applied in revision 18

| id | finding | verified against | repair |
|---|---|---|---|
| B-1 | DTP-7's row still said "STOP steps are a minority" — the inference attempt 16 C-1 withdrew from §3.4 | state file `:129`; `uart_rtf3_after.txt:200` | row aligned to §3.4's wording |

### Conditions, both applied

C-1 R0471's 906,800 steps/s divides the R0375 stage's 26,916,013 steps
(`R0445…/gate4_result.md:16`) by R0446's busy-guest median — the busy
guest's own count gives ≈ 905,800; flagged, the figure stands to 0.1 %.
C-2 the §7 row's "the 12 points are its cost" decomposed as §0/§3.8 do.

### Minor, all applied

M-1 exec doc `:661` annotated as blank/superseded. M-2 `am_audio_rpi4.h`
named before `:60–64`, `:78`. M-3 `uart_rtf3_after.txt:8–9` listed. M-4
the track state's §2 R-PERF1 pointer `:203` → `:205`.

Revision 18 committed for attempt 18.

## Attempt 18 — verdict PASS WITH CONDITIONS (on revision 18; the reviewer labelled one factual error "blocking" while passing — treated as a condition to apply AND as grounds for a confirming attempt 19)

| id | finding | verified against | repair (revision 19) |
|---|---|---|---|
| B-1 | §4.4 called the console ring shared state "the PL011 drains" — Core 0 drains it itself (`uart0_tx_drain`) at B4/B8; no second agent | `uart0.c:174–183`, `:98` | restated: Core-0-private, listed for completeness |
| C-1 | `am_machine_t` is 1,333,048 bytes today, not R0398's 1,310,928 | `main.c:188` | today's figure given [C], the exec doc's dated |
| M-1 | the release document's exec-doc `:661` entry was still unannotated (recorded as done at attempt 17 — not done) | exec doc `:661` blank | annotated, verified by grep |
| M-2 | "each measured or bounded" overstated B6's health round-trip — only R0447's flip figure (1,846 µs) exists as a proxy | `main.c:2785–2786` | stated |
| M-3 | §0's B6 read list omitted `timing.frame` | `guest.c:944` | added |

Revision 19 committed for the confirming attempt 19.

## Attempt 19 — verdict PASS WITH CONDITIONS (on revision 19; nothing blocking; 2 conditions, 3 minor; all attempt-18 repairs confirmed; every citation re-opened, all arithmetic and both sweeps reproduced)

| id | finding | verified against | repair (revision 20) |
|---|---|---|---|
| C-1 | "the per-field input visibility" said of all input in §0, §1's B3 bullet and §5 — it is the keyboard's alone (the pointing family's cadence is ratified, A1 item 9) | `0034:729–730`, `:957` | all three say "the keyboard's" |
| C-2 | "drains it at B4 and B8" — `hal_wait_cb` does not call `uart0_tx_drain`; the drain runs at B4 (`main.c:1961`), on every `uart0_putc` (`uart0.c:210`) and in uart0's own stall/flush loops (`:199`, `:217`) | `main.c:313–317`, `uart0.c:199/210/217` | sites named exactly |
| M-1 | R-PERF1's ratios tagged [M] without environment (DTP-1) | state file `:205`, `:243` | `[M, board, the R0475 sitting of 2026-09-20]` |
| M-2 | "≈ 5.2" uncited at its own mention | R0485 `:293` | cited with the range 5.0–5.4 |
| M-3 | the paced path also runs `gov_arm_instrument` and one producer call the rung omits | `main.c:1119`, `:1144` | named |

Revision 20 is the frozen text. Nineteen attempts; seventeen FAIL; the
last two PASS WITH CONDITIONS, applied.
