# The HAL and the execution boundary — what the platform layer does to the temporal ownership the machine model has

**DTP Research Release E (R0491), revision 20 — 2026-09-23** (revision 1
failed its blind review on 7 blocking findings, revision 2 on 4,
revision 3 on 3, revision 4 on 2, revision 5 on 2, revision 6 on 3, revision 7 on 3, revision 8 on 2, revision 9 on 2, revision 10 on 1, revision 11 on 2, revision 12 on 1, revision 13 on 3, revision 14 on 2, revision 15 on 1, revision 16 on 1, revision 17 on 1; revision 18 PASS WITH CONDITIONS applied as
revision 19; revision 19 PASS WITH CONDITIONS at the confirming attempt
19, applied here —
`docs/gate2_blind_review.md`; the largest reversed the release's one
"LIMITS" verdict — the line ceiling on Denise's run is the machine
model's, not the HAL's; revision 3 corrected the ladder's environment,
the CPU's observation point, the board/host attribution of the PMU
figure, and R0490's finding ids; revision 4 costed the HAL loop at the
STOP cadence, named the synthetic guest behind the 8.9 %, and fixed the
write-through's cadence; revision 5 found the one §8 E boundary the
release had measured and not dispositioned — the sinks' work done inside
the colour clock — and the reset item reachable from the field hook; revision 6 removed a
run I had attributed to the PMU figure without a capture naming it, and
reversed the direction of the 8.9 %'s transfer to the real workload;
revision 7 re-anchored that transfer at the with-HAL reading, moved the
PMU figure to the stage that actually printed it, and separated the
pointing family — whose field cadence ADR-0034 A1 ratifies — from the
keyboard's coarsening; revision 8 named the ladder's guest correctly —
the 854-byte busy guest run under R0375's METHOD, not the R0375 stage's
547-byte program — and took the PMU figure from the ladder's own sitting; revision 9 added
the wait hook — a third site that posts input into the models, with
machine time stopped — and swept the PMU range properly; revision 10
recorded the status line's read of machine state at its own cadence and
swept the L2 figure's provenance; revision 11 carried §3.1's reset
carve-out into §0 and §5; revision 12 removed a predicate I had
attributed to the write-through unverified, and propagated the carve-out
to the register; revision 13 restated §3.4's STOP clause as the bound it
is and cited the period count; revision 14 corrected a line-length I had misread from a
buffer bound, carried the reset carve-out to the CPU, and withdrew a
PMU-boot identification six readings share; revision 15 relabelled the
reciprocal's residue — the ladder removes only the costs it carries, so
the 10.4 points are a lower bound on the HAL — and disclosed the R-PERF1
anchor's pre-R0483 console stop; revision 16 added the bring-up stages
— HAL code that writes COLOR00 into the chipset and elapses the machine
itself before the guest runs — which R0485's own table had and I had
dropped; revision 17 re-attributed the 28,300/s drain figure to the R0446
busy guest its own record names, and gave the Kickstart boot's rate from
R0490's capture; revision 18 propagated attempt 16's STOP-share
withdrawal to the register and flagged the inherited step-count mix in
R0471's arithmetic; revision 19 applied attempt 18's conditions — the
console ring is Core-0-private, not shared state, and `am_machine_t` is
1,333,048 bytes today; revision 20 applied attempt 19's five conditions).
Model in force this
session: Fable (read from the session, not assumed; a research release runs
on the main session under the Gate Model Policy — recorded per rule 14).
Evidence classes as the brief defines them: **[M]** measured (run named,
environment named), **[D]** derived from the source at the line cited,
**[I]** inferred from evidence, **[E]** estimated, **[H]** hypothesis;
**[C]** a constant read from the code at the cited line (R0485's class,
kept where its rows are quoted). No `src/` change; nothing was run on the
board for this release — every board figure is a committed capture of an
earlier sitting, cited by file and line.

Reads: R0485 (E1–E5, §3, §4's loop row, §5, §6, §7.15–7.17), R0486 (§2, §4, B1, B3, P1),
R0487 (§3, §4, §5.2–5.3, the hand-over at §8 row 14), R0490 (§3.5–3.6,
§5, F-D1/F-D3/F-D4, the flush sets, F-D7 [H]);
ADR-0034 D2/A1, ADR-0037 D5, ADR-0044 D1/D2/D3/D5, ADR-0046 D2,
ADR-0048 (`:73`, `:79–80`),
ADR-0052 D1/D2/A1, ADR-0054 D1, ADR-0056 C-AD1/D1/D2/D7/R-AD3, ADR-0057 D2/D6,
ADR-0059 D3/A2, ADR-0061 A1; `Aminds_Bare-Metal_Multi-Core_Exec_v1.4.md` (the proposed
execution architecture, not an ADR: Sec. 5, 6, 6.1, 7, 10, 11, 13, 14,
18.2, 21.1, 23, `:1819–1823`); `src/hal/rpi4/{guest.c, main.c, am_fb_rpi4.c, am_audio_rpi4.h,
am_audio_rpi4.c, uart0.c, kbd_input.c, am_sd_rpi4.c, am_storage_rpi4.c,
am_storage_rpi4.h, boot.S,
guest_image.h, guest_image_busy.h}`, `src/machine/{am_bus.c, am_chipset.c,
am_machine.c}`, `include/aminds/{am_bus.h, am_timing.h,
am_chipset.h, am_engine_profile.h}` at the lines cited. A citation pass was made over this revision before review
(DTP-3, DTP-6): every line below was re-read at HEAD.

The brief's question for this release (§8) is not "what can we parallelise
in the HAL" but **"does the HAL and execution architecture preserve or
obstruct temporal ownership that already exists in the machine model?"** —
answered constraint by constraint, each classified historical /
Aminds-architectural / execution (§8 G, "this distinction is mandatory").

## 0. The result in one paragraph

While a guest runs, the HAL crosses into or out of the machine at **four
cadences**, and reads it at two more (the step — B5, one colour clock per step under STOP,
§3.4 — and every 5 s of machine time, the status line's read of the frame
counter, the PC, DMACON, BPLCON0, COLOR00, the disk counters and the
drive's state, B6):
the
line (the display sink's `on_line`), 64 colour clocks (the audio sample),
the field (the sink's `on_frame` at the wrap; the guest loop's `on_field`
after the step — the governor's flip and clean, the input models' tick, the
disk change, the storage write-through) and every 32nd step (the drain:
the audio producer, the input poll INTO the models, the console's transmit
ring) — plus, while machine time stands still, the audio producer's call
on every iteration of the throttle wait and the WAIT HOOK (`hal_wait_cb`,
`main.c:313–317`: the audio producer and the input poll) on the spins of
the framebuffer's clean and mailbox waits, the console's transmit wait
and the card's status polls and block transfers — R0485 E3's three coarse machine
exits (line / 64 CCK / field) plus the three HAL-loop hooks this release
adds to the list (the drain, the throttle-wait producer, the wait hook)
and the storage stop points, enumerated here at the code and costed on
the board where a capture exists — the draw, the audio and the pacing by
the ladder that follows, the status line and the stop points by their
releases (§2), the wait hook and the throttle-wait producer not at all: on
the R-PO stage's busy guest — **`k_guest_image_busy`, an 854-byte timed
loop in RAM (`guest_image_busy.h:18`, loaded by `guest_measure_busy`,
`guest.c:366`), timed by R0375's METHOD (`main.c:2961`; `guest.c:316`, "same frozen R0375
method as guest_run") but not the R0375 stage's 547-byte program
(`guest_image.h:18`) — the R0467 capture's header says "the same frozen
R0375 program" (`uart_rtf3_after.txt:8–9`), loose prose the code corrects; no Kickstart, not Amiga
software** — the draw, the
audio and the pacing together cost **12 of 135 capacity points, ≈ 8.9 %
of THAT guest's speed — the draw 6, the audio 3, the governor 3** [M,
board, R0467's capture of 2026-09-17, the standard image's R-PO stage —
which has no input path at the drain, no card storage path (`main.c:533`,
"no SD card and no R0463" — the drive model is present in every row), no
status line and no stop points (the wait hook's poll runs only inside the
pacing rung's mailbox and clean waits, B8, unmeasured); the status line and the stop points are costed by
their own releases in §2, the input poll's and the disk change's HAL-side
cost are unmeasured anywhere — entered in DTP-7]. The ratio may not be ASSUMED to
carry to the Kickstart or demo workload — it is re-derived below, and lands
near the same value for a stated reason: the draw's 6 points are a near-fixed
per-frame cost against a synthetic guest's denominator, and the real
workload runs **unpaced** at 1.15–1.26× with both sinks (R-PERF1,
`PLATFORM_INPUT_MILESTONE_STATE.md:205` — unpaced because the R0475
defect broke the throttle wait on its first iteration, `:243`; the
governor's per-field work — deadline arithmetic, flip, clean, controller —
still ran, the same governor path as the ladder's `+pacing(capacity)` rung,
`main.c:1077–1081`, plus the LEAD read, `gov_arm_instrument` and one throttle-wait producer
call per field that the rung omits — `:1127`, `:1119`, `:1144`). So the run's ratios — 126, 124 ×5, 115, 117, 116,
123, 124, 123, minimum 115 (`:205`) — are WITH-HAL readings [M, board, the R0475 sitting of 2026-09-20]. Carried
by the reciprocal [I, from the ladder, assuming the HAL's cost fixed per
Amiga-second]: the ladder's `1/1.26 − 1/1.35 = 0.053` for the sinks and
`1/1.23 − 1/1.26 = 0.019` for the pacing, removed from `1/1.15` at the
minimum, give **the machine plus the HAL work the ladder does not carry**
(the status line, the drain's input poll, the wait hook, any stop point —
DTP-7's unmeasured items) `1/0.797 ≈ 125.4` — the draw, the audio and the
pacing ≈ 10.4 points, ≈ 8.3 % of speed and ≈ 41 % of the headroom above
real time (10.4 of 25.4); at the run's maximum 1.26×, ≈ 138.6, ≈ 12.6
points, ≈ 9.1 % of speed and ≈ 33 % of headroom (12.6 of 38.6). **Across
the measured range those three parts are ≈ 8.3–9.1 % of the real
workload's speed — about the busy guest's 8.9 % — and ≈ 33–41 % of its
headroom above real time, against 12 of 35 = 34 % on the busy guest; a
LOWER BOUND on the HAL's share, since the rest of the HAL sits in the
base** — each end of the range chosen where it makes the HAL's share LARGER
(the minimum for headroom, the maximum for speed), conservative against
understating the HAL's cost; unmeasured as a difference. One more disclosure on the anchor:
R-PERF1's sitting is 2026-09-20 (`:205`, `:243`), before R0483 (opened
2026-09-22, `R0483…md:3`) moved the console print into a ring, so those
ratios include a console stop the shipped image no longer pays — 281
bytes at 115200 8N1 = 24.4 ms of stopped machine per 5 s (`:205`), ≈ 0.65
capacity points at 115 — inside the base, not the 10.4. It **preserves** every ownership the
machine model has and **limits none of them**: the blitter's Class B run
(R0490 §3.5, "Class B on the evidence", `:709`) crosses no HAL boundary
except through chipset reset, flush item 8, which `ks_field`'s /KBRST
path raises (§3.1's carve-out — an event of the whole machine, not a
shortening of the run); the other seven items are machine-internal;
Denise's run ends at the line because `den_flush` runs at `hpos == 0`
inside `am_chipset_tick` whether or not a sink is attached
(`am_chipset.c:10293–10294`; the ladder's `+hook = none = 135` bounds the
sink's own call below its ±1-point resolution, not at zero) — a ceiling of the machine model's per-line
Display Representation (ADR-0037 D5, ADR-0054 D1), Aminds-architectural,
carried to F and G as the model's, not the HAL's; the audio engine's run
ends at the 64-clock sample the HAL consumes synchronously — the output
queue behind it (ring plus queued DMA segments) holds ≈ 41 ms of OUTPUT slack that would let an off-core producer
deposit a sample late, but gives the machine model no production slack
(the premise stated in §3.3); and it **obscures** nothing. The execution
reality bounds every Class C/D form the same way: **one core runs Aminds**
— cores 1–3 park in `wfe` with no release address (`boot.S:24–32`), and
the execution document's Sec. 21.1 lists the rest: no vector tables, DAIF
masked, no interrupt controller — so the cross-core join latency R0490's
F-D7 leaves as [H] cannot be measured here without a `src/` change to the
boot path, which this track excludes (state file §5); Release H can state
its order from the architecture, not measure it. The one place the shipped
image is coarser than a ratified rule is the keyboard: ADR-0034 D2
ratifies scanline-boundary visibility, the image ticks the keyboard model
once per field (R0470's I-KB2) — Aminds-architectural, disclosed; the
pointing family's field cadence is itself ratified (ADR-0034 A1 item 9,
`0034:726–732`, "the model presents the full pin state of both ports on
every field tick"), a ratified Aminds-architectural grain, not a
divergence. To the brief's §8 E ("artificial serialization that is not
required by the historical machine … document it separately", brief
`:390–392`): **two boundaries answer it, each documented separately** — the
keyboard's per-field visibility (§3.5, Aminds-architectural), and the
presentation work the sinks do INSIDE the colour clock (§3.8, execution):
both sinks are called synchronously from `enter_one_cck` with no clock
advancing while they run, so the draw's 1,280 stores a line and the
audio's tap are serialised into machine time — the 6 + 3 points of §2 are
that serialisation's measured cost (the audio's 3 being the tap plus B4's
producer, undecomposed), and the governor's 3 at B3 the same
kind. The historical Denise fed the CRT without stopping the bus. No
constraint found here reorders anything the machine does; these two
lengthen its clock or coarsen its input.

## 1. The boundaries, as they are [D, C]

The shipped Kickstart image runs `guest_run_kickstart` (`guest.c`), one
loop on Core 0, one `am_machine_step` per iteration. What crosses the HAL
boundary, at what cadence, and where:

| # | boundary | cadence | site | what crosses | direction |
|---|---|---|---|---|---|
| B1 | the display line | once per published line (the hook is inside `am_chipset_display_line(...) == AM_OK && line.units > 0u`, `am_bus.c:179–180` — every line of the PAL frame publishes today: 312 a frame with LACE clear (`am_timing.h:113`), 313 in the long field under LACE (`:176–177`); `den_units` counts every hires period — four a clock, `am_chipset.c:9113`; 908 on a PAL line, 912 being the buffer BOUND `AM_CHIPSET_DEN_LINE_PERIODS`, "not a line length", `am_chipset.h:1360–1365` — at `:9062` from `:9208`, so blanking lines publish too), of which the 256 window lines store (`am_fb_rpi4.c:604–610` returns early outside 44–299) | `am_bus.c` → `sink->on_line` → `fb_on_line` (`am_fb_rpi4.c:566` ff.) | the finished Display-Representation line → 1,280 stores with LACE clear (two rows), 640 woven (R0488) | machine → platform |
| B1′ | the field wrap | once per frame, on the published line at `vpos == 0` inside `enter_one_cck` (under the same `:179–180` condition) | `am_bus.c:184–186` → `sink->on_frame` (`fb_on_frame`, a no-op in the shipped sink, ADR-0044 D3) | nothing today; the boundary exists | machine → platform |
| B2 | the audio sample | every 64 clocks, 1,106.6 a frame with LACE clear (70,824 / 64), synchronously inside `enter_one_cck` | `am_bus.c:220–222` (`cck % 64 == 0`) → `audio->on_sample` → the ring (`am_audio_rpi4.c`) | one stereo pair | machine → platform |
| B3 | the field, after the step | once per frame | `guest.c:850–854` (`on_field`) → `ks_field` (`main.c:2192`) | OUT: `gov_field_paced` → `gov_present_gated` (reading `timing.lace`/`lof`, `main.c:1059–1060`) (the flip and the clean — per present, per pair under LACE, R0488) and the elastic controller's step; the LEAD read; IN: `kbd_input_poll` once more, then `am_kbd_model_tick(AM_KS_FIELD_US)` and `am_pointing_model_field` (the models advance the CIA and port seams — the field is where input becomes machine-visible), `/KBRST` (R0475), the disk change `am_disk_select_take` → `ks_disk_swap` (`main.c:2116`; DSKCHANGE into the machine, a card stop of its own), the storage write-through `ks_write_through` at a stop point (ADR-0059 D3/A2) | both ways |
| B3′ | the throttle wait | every iteration of `gov_field_paced`'s wait loop, while machine time stands still | `main.c:1136–1144` → `am_audio_rpi4_drain` (`:1144`) | the audio producer: on the DMA path this call refills freed segments (the FIFO is 64 words ≈ 577 µs, ADR-0056 R-AD3; 144 µs is the polled fallback's rule — `:1140–1143`), and the wait lasts milliseconds | platform ↔ platform |
| B4 | every 32nd step | `DRAIN_EVERY` (`guest.c:345`) — `steps / 32`, workload-dependent: ≈ 166 a field on the heavy demo, ≈ 2,113 on the Kickstart screen (B5's step counts; `main.c:1944`'s "about 28,300 times a second, 566 per field" is R0471's Gate 0 figure from R0446's timed BUSY guest — 906,800 steps/s, `R0471…/docs/research_gate0.md:215–221` (R0471's arithmetic divides 26,916,013 — the R0375 stage's step count, `R0445…/docs/gate4_result.md:16` — by R0446's busy-guest median 29,681.5 ms; the busy guest's own 26,885,971 steps give ≈ 905,800 steps/s, ≈ 28,300 drains/s — the figure stands to 0.1 %) — which that record itself excludes from the Kickstart stage, `:223–225`; the shipped Kickstart workload's rate is ≈ 1,705 a field on the boot, `chipdep_ks_boot.txt:89`'s 54,573 steps a frame, and ≈ 2,113 on the screen) | `guest.c` → `ks_drain` (`main.c:1952–1962`) | `audio_drain_cb` (the ring → the DMA chain's free segments — the producer, `guest.c:340–344`), `kbd_input_poll` (UART0 RX → the bridge → `am_kbd_post_event` / `am_pointing_post` — **writes into the two input models' queues**, `kbd_input.c:43–78`, `:109–115`), `uart0_tx_drain` (the console's ring → the wire) | platform → the models' queues; platform ↔ platform |
| B5 | the step | every `am_machine_step` — heavy 5,318 a frame, KS screen 67,611 (the captures' `steps` over 1,000 frames, `chipdep_demo_heavy.txt:2`, `chipdep_ks_screen.txt:2`) | the loop body from `guest.c:826` | reads: `cpu.pc` (`:826`, consumed on the failure path), `timing.cck` before and after (`:827`, `:846–848`), `timing.frame` (`:850`), CIA-A's LED pin (`:915`, per step because the ROM's 15-clock pulse would escape a sparser sampler — R0485 §4's loop row) | reads only |
| B6 | the status line | every 5 s of machine time (`KS_STATUS_CCK`, `guest.c:737`) | `guest.c:930` ff. → `ks_on_status` (`main.c`) | the line's characters into the console's transmit ring (a copy since R0483, `uart0.c:83–100`: a print used to spin 32.8 ms with no clock advancing) — 378 bytes at R0483 (`uart0.c:85–86`), more since R0489's `aw:` block (`main.c:1731` ff.) and the keyboard counters — the current length unmeasured (R0489 discloses ≈ 70 more characters, ≈ 6 ms per 5 s on a polled UART, `main.c:1724–1725`) — **and one mailbox round-trip** for the SoC's temperature and throttle flags (`am_fb_rpi4_query_health` at `main.c:1832`; the header `:1696–1701`), the wait hook (B8) running while it spins; READS of machine state to fill it: `timing.frame`, `cpu.pc`, `chipset.dmacon`, `bplcon0`, `den_color[0]`, the disk counters, `drive.motor/cyl/side/trk_dirty/chng`, `dsk_active`/`dsk_len` (`guest.c:944–1010`; R0485 §4's status-line row, `:197`) | machine → platform (the reads); platform only (the print) |
| B7 | the stop points | every field, when a committed track's sectors are pending — `ks_write_through` is `ks_field`'s last statement (`main.c:2282`; ADR-0059 A2: "WRITE-THROUGH REPLACES THE SCHEDULE … within one field", `0059:1346–1348`; the periodic write-back kept as a backstop, `:1385–1386`) — and at a disk change | `ks_write_through`, `ks_disk_swap` | card I/O with machine time stopped (the write-through decides on the medium's `generation` and the retry's frame test, `main.c:2003`, `:2012–2014`; the writes-quiet predicate `ks_quiet`, `:1350–1360`, installed at `:1591`, belongs to the periodic write-back backstop, `am_storage_rpi4.c:892–907`, not to the write-through); `gov_prime` (`main.c:1014`) re-anchors after a stop of a field or longer (`main.c:2089–2090`), a shorter one is absorbed | platform only; machine time does not advance |
| B8 | the wait hook | on the spins of a platform wait, while machine time stands still: the framebuffer's clean (every 1,024 cache lines, `am_fb_rpi4.c:160–163`) and its mailbox waits (`:180–181`, `:189–190`), the console's transmit stall (`uart0.c:195–197`) and flush (`:219`), and every status poll and every block of a card transfer (`am_sd_rpi4.c:41–45` via `sd_hook`; "up to 5 s of it", `main.c:2802–2805`) | `hal_wait_cb` (`main.c:313–317`), installed at `main.c:2794`, `:2798`, `:2806` in every image whose PWM audio init succeeded (`if (au_status == 0)`, `:2783`) | `audio_drain_cb` (the producer, first) and `kbd_input_poll` — **input posted into the two models' queues** at a third site and cadence, one that carries no machine time | platform → the models' queues; platform ↔ platform |
| B9 | the bring-up stages (before any guest runs) | R0436's framebuffer stage: a COLOR00 write per published line and `am_bus_elapse(…, 1u, …)` per colour clock (`main.c:2715–2719`); R0438's audio stage: `am_bus_elapse(…, 64u, …)` per sample (`:2919–2920`) — in every image, Kickstart included (no `AMINDS_KICKSTART` guard between `main.c:2285` and `:2955`; the Kickstart capture ran them, `R0463…/uart_boot2_attempt3_written.txt:83–86`) | HAL code owning the clock advance itself, outside `am_machine_step`; the register write through the real decode `am_chipset_custom_write_offset` (the call `:2715–2716`; the stage's own statement of intent `:2644–2645`) | a Denise input from OUTSIDE the model (COLOR00 — Denise's flush site 1, R0485 §4's row, `:195`), and machine time advanced by the HAL | platform → machine (a register write and the clock itself) |

One crossing is not in the shipped image and is named so it is not
missed: the bus trace hook (`am_bus_t.trace`, `include/aminds/am_bus.h:524`, attached by `am_bus_trace_attach`, `:772` — the shipped HAL never attaches it; the machine tests, `tests/bench/bench_trace_hook_cost.c` and the R0487/R0490 host tools do). The ARM PMU block is NOT such a crossing: every image prints it once
after the R0375 stage (ADR-0057 D6 item 0, `0057:250–254`; the placement `main.c:562–564`); the per-engine
profiler (`AM_ENGINE_PROFILE`: its stage from `main.c:3450`, its macros
`am_engine_profile.h:154–162`) is the research-only
instrument. The storage's READ side — the ADF load at boot and at a disk
change — is a stop-point transfer of B7's kind (the medium is loaded with
machine time stopped), not a running boundary.

Outward, the finest PUBLISHED grain is the sample (B2, 64 clocks), then
the line (B1, 227 clocks), and the finest outward READ is B5's, one colour
clock per step under STOP; INTO the machine, while a guest runs, nothing
crosses at a finer grain than the 32-step drain — 32 steps ≈ 426 clocks on the heavy demo and ≈ 34 on
the Kickstart screen (B5's step counts), and one colour clock per step
under STOP (§3.4); B3′ and B8 run only while machine time stands still.
**No HAL code runs inside `am_chipset_tick`**: the machine model calls out
only through the two sinks and the trace hook. What crosses INTO the
machine does so at four grains (a different four from §0's cadences,
which count both directions while a guest runs): the models' queues at the drain (B4,
platform data queued, not yet machine-visible), the same queues from the
wait hook (B8 — at the platform's own pace, carrying no machine time),
the models' seams at the field (B3, where it becomes visible to the CIA
and the ports) — and, before any guest runs, the bring-up stages' COLOR00
write per line with the clock advanced by the HAL itself (B9: the one
place HAL code owns the clock and drives a Denise flush from outside the
model; bring-up only, no guest, no measurement).

**The three-way classification of the boundaries' grain:**

- B1's grain, the line, is **Aminds-architectural** and belongs to the
  machine model, not the HAL: the Display Representation is per line
  (ADR-0037 D5), the sink is invoked per completed line (ADR-0044 D1, D2;
  D5 is the mapping of units to columns and lines to rows), and Denise's
  deferral flushes at the line boundary inside the tick (ADR-0054 D1,
  `am_chipset.c:10293–10294`) whether a sink is attached or not. The Amiga
  publishes no line — Denise emits a pixel stream — so the grain is not
  historical; and the CALL is not an execution constraint — `+hook = none`
  bounds it below the ladder's ±1-point resolution (ADR-0052 `:460`, ±1 =
  ±0.01×), not at zero — while the WORK the shipped sink does inside that
  call is (§3.8).
- B1′'s grain, the field wrap, is **Aminds-architectural**: ADR-0044
  D1/D2's boundary (`0044:58`, `:109`), with D3's no-op sink behind it
  today (`:145`).
- B2's grain, 64 clocks, is **Aminds-architectural**: ADR-0046 D2 chooses
  K = 64 CCK as a time-domain guarantee ("64 CCK is shorter than the
  Amiga's minimum output sample period (≈ 124 CCK at the fastest
  AUDxPER)", `0046:93–96`) — the Amiga has no sample clock; Paula's
  per-period output is what is historical and what the sample renders.
  **R0490 classified this cadence the other way** ("historical
  constraints: the 64-clock sample cadence and the AUDxIR instant",
  `chipset_temporal_analysis.md:788–790`); the divergence is decided here
  for ADR-0046's reading — the cadence is Aminds's choice, the AUDxIR
  instant is historical — and recorded against R0490 in the track's
  register rather than edited into a frozen release.
- B3's grain, the field, is **Aminds-architectural for the flip** — a
  Platform Output convention (ADR-0052 D2's double buffer and zero-copy
  flip, `0052:56`; A1.1's clean, `:371`; R0488's field pair): the Amiga
  publishes no field any more than it publishes a line, its scan-out is
  continuous, and the field is the historical unit the convention CHOSE —
  and **Aminds-architectural for input and for the write-through's CADENCE**
  — the KEYBOARD's ratified rule is finer (D2), the pointing family's
  field cadence is itself ratified (A1 item 9) — §3.5; "within one field" is ADR-0059
  A2's ratified decision (`0059:1346–1348`), a Platform Output convention
  — while the stop's DURATION, the card's latency, is **execution** (B7's
  bullet below).
- B4's grain, 32 steps, is **execution**: the audio producer's cadence
  (`guest.c:336–345`, ADR-0056 D7's conservative FIFO rule), onto which
  R0474 composed the input poll (`main.c:1936–1947`: the mouse's byte rate
  needed the UART drained oftener than the field) and R0483 the console
  drain.
- B3′ is **execution**: the audio producer kept alive through the idle
  that holds time.
- B5, B6 and B8 are **execution**: bookkeeping, diagnostics, and the
  platform keeping its own devices fed while it waits on itself.
- B9 is **execution**: bring-up instrumentation that exercises the sinks
  before the guest exists; it touches no run a guest owns.
- B7 is split: the write-through's CADENCE is **Aminds-architectural**
  (ADR-0059 A2, within one field of a commit); the stop's DURATION, the
  card's latency paid in wall time, is **execution** (§3.6).

## 2. What each boundary costs [M, board; D for the split]

The R-PO stage's ladder is the measurement, taken on the board on the
standard (non-Kickstart) image (R0467's "after" capture,
`releases/R0467_Drive_Tick_Cost/docs/evidence/uart_rtf3_after.txt:211–226`: none ×4 at `:211`, the thermal-matched ladder at `:215`, the pacing line at `:225`, the overhead line at `:226`),
run by Francesco 2026-09-17. Two environments in one capture: the rows
`none`, `+hook`, `+fb`, `+fb+audio` run with the drive model present and
**no medium in DF0** — `main.c:3194–3203` passes no drain callback for
`n0`/`+hook`/`+fb` and `audio_drain_cb`, not `rpo_disk_drain_cb`, for
`+fb+audio`, so `g_rpo_disk_pending` is never consumed in those runs
(`:25`, "this image has no diskette", corroborates); the pacing stage's three
runs insert a zero-filled static medium from inside the run
(`main.c:505–551`, `g_rpo_disk_pending = 1` at `:3353`, `:3361`, `:3381`)
— `busy+output`, `+pacing(capacity)`, `paced` — so the drive's event-scheduled word boundary (ADR-0061 A1, R0467) is live
only in those. The 6/3 split is internal to the first environment; the
governor's 3 is internal to the second — the capture subtracts it itself,
"governor overhead = (busy+output) − capacity = 0.03×" (`:226`), both
terms medium-inserted (`:3351–3352`: each of the stage's three runs arms
the insert again); the table's `+fb+audio = 126` (no medium) and the
pacing stage's `busy+output = 126` (medium) are two measurements that
coincide, not one; capacity points are the busy guest's speed
× 100, `none` = the machine with no sink attached; `throttled = 0x0`
throughout, `none` flat at 135 four times):

| configuration | capacity | delta | what it buys |
|---|---|---|---|
| `none` | 135 | — | the machine alone |
| `+hook` (a sink that copies nothing) | 135 | 0 | B1's call and B1′: the boundary's own cost is below the reading's ±1-point resolution (ADR-0052 `:460`), not measurably nonzero |
| `+fb` (the shipped sink) | 129 | **−6** | B1's stores: 1,280 a window line, the LUT lookups, the clamp |
| `+fb+audio` | 126 | **−3** | B2 and B4's producer: the ring, the segments, the resampler |
| `+pacing(capacity)` | 123 | **−3** | B3's governor half (`gov_field_measure`, `main.c:1083–1090`: deadline + present, no input, no reset, no disk, no write-through): the deadline arithmetic, the flip round-trip, the clean (whose budget under A1.3(ii) — the option not chosen — is ≈ 150 µs a present, `0052:457–459`; not a measurement), the controller — "governor overhead = 0.03×" on the capture's own line |
| `paced(throttle ON)` | 100 | — | real time held |

So the draw, the audio and the pacing are **12 of 135 points ≈ 8.9 % of
the busy guest's speed** — the R-PO stage has no input path, no card
storage path, no status line and no stop points, so this is not the whole
HAL's cost — and the draw is twice each of the other two. The remaining 23 points — 123 → 100 — are the throttle wait, the
idle the governor spends holding Amiga time (R0485 §5's "decouple machine
time from wall time"), not a cost. [M, board.] The corresponding host
figures do not exist: the HAL does not run on the host (R0485 §6's profile
is the model's alone), which is the one place this release cannot use the
host proxy.

Two further costs are measured and bounded by earlier releases and stand as
their rows say: the status line (B6), which cost the machine 32.8 ms of
stopped time per print until R0483 made the print a copy into a ring
(`uart0.c:83–100` — the demo's five-second audio gap, R0483's own finding)
and now costs the characters' copy and one mailbox round-trip; and the
storage stop points (B7), during which machine time does not advance by
design (ADR-0059 D3) and whose stops are measured per commit — the first
commits after boot 156–218 ms in the `r0484-bench` sitting's second and
third captures (`:217`) and **333 ms** at
worst in the record (`wt_max_stop_us=333018`,
`PLATFORM_INPUT_MILESTONE_STATE.md:211`; `wt_first_stop_us=175391`,
`wt_long_stops=3`, `:216`), every later commit 2.7–4.1 ms (`:217`) — an
open, unattributed finding of the Platform Input milestone, not this
release's.

## 3. Does the HAL preserve, enable, limit or obscure the machine model's temporal ownership?

Taken against what A–D established, participant by participant.

### 3.1 The blitter's per-slot run (R0490 §3.5 / F-D4, Class B) — PRESERVED

The blitter's eight flush events are all inside the machine: chip-RAM
reads and writes against the pending ranges, the DMACONR read, the end
instant, register writes, the DMA gate, self-overlap, reset. **Seven of
the eight are reachable from no HAL boundary; the eighth, chipset reset,
is** — `ks_field` (B3) calls `am_machine_reset` when the keyboard model
asserts /KBRST (`main.c:2224–2225`; R0490 item 8 names the machine reset
and the CPU's RESET as its sources, `:676–679`). A reset materialises the
pending run to the clock it reached and drops the latched word (R0490 item
8): an event of the whole machine that ends every run at once, not a
shortening of the blitter's ownership between resets — the PRESERVED
verdict stands with that carve-out. B1 consumes Denise's lines, not the blitter's RAM; B3's
flip presents the framebuffer, not chip RAM; B5's reads touch the CPU's PC
and a CIA pin. A run-granular blitter therefore needs nothing from the HAL
and is obstructed by nothing in it — the HAL neither sees the run nor
lengthens or shortens it. *(Historical constraints bind the run — BZERO,
the slot stream; the deferral is Aminds-architectural; the HAL contributes
no constraint.)* [D]

### 3.2 Denise's run (R0446, Class B in force) — PRESERVED; the line ceiling is the model's

R0486 measured the frontier: 314 flushes a frame on the demo (mean run
224.6 clocks) and 418 on the Kickstart screen, the line boundary 312 in
both and the input writes 2.0–7.1 a frame on the demo and 106 on the
Kickstart screen (R0486 §4's table, `:229–231`; R0486's finding B3). **On the demo essentially every Denise
flush is the line boundary** — and the line boundary is `den_flush` at
`hpos == 0` inside `am_chipset_tick` (`am_chipset.c:10293–10294`, ADR-0054
D1), which runs with no sink attached at all. The ceiling on Denise's run
length is therefore the machine model's per-line Display Representation
(ADR-0037 D5) — an **Aminds-architectural** constraint that lives in the
model, not in the HAL, which merely consumes what the model publishes (its
call below the ladder's ±1-point resolution: `+hook = none`). Whether a band- or field-granular
representation would let Denise's run span lines, and what that would be
worth, is a machine-model question for F and G, not answered here: R0486's
1.4 % `busy_real` [M, host] is the per-clock pending-run bookkeeping plus
the per-period replay (R0486 `:54–55`), neither of which shrinks with a
longer run, so no bound on that value is derived from it. Denise's other
flushes — a register write, a CLXDAT read — are historical (the machine's
own observers). *(Revision 1 called this the HAL's one LIMITS verdict and
bounded it at ≤ 1.4 %; attempt 1 B-1 and B-6 — both withdrawn.)*

### 3.3 Paula audio's run (R0490 §3.6, Class B) — PRESERVED, with the output slack stated exactly

The audio engine's Class B run ends at the sample, and the sample is B2:
`on_sample` is called synchronously at every 64th clock inside
`enter_one_cck` (`am_bus.c:220–222`), so **the machine model has no
production slack beyond the sample clock** — the 64 clocks R0490 §3.6
records (`:748–749`) are internal to the run and end at B2; the mixed pair
must exist at that clock. The same reset carve-out as §3.1 applies: audio's
flush item 6 is chipset reset (`:763–764`), reachable from B3. What
lies behind the boundary is the HAL's output queue: a 4,096-pair ring
(`AM_AUDIO_RPI4_RING_CAP`, `am_audio_rpi4.h:55`) from which the drain (B4)
refills the DMA chain's segments (`guest.c:340–344`; the whole queue — ring
plus queued segments — is held at `TARGET_FILL` 2,304 pairs,
`am_audio_rpi4.h:60–64`, `:78`, ≈ 41.6 ms, ADR-0056 C-AD1), the DMA channel feeding the PWM FIFO
(ADR-0056 D1, D2). That ≈ 41 ms is OUTPUT slack: nothing in the machine
reads the mixed sample — structurally: `am_chipset_audio_output` has one
caller in `src/`, the bus's tap (`am_bus.c:224`), and the pair is that
call's local; R0490 §3.6's flush set names a CPU read of AUDxPT/AUDxDAT
(`:760`), a register, never a sample (its "no cross-participant RAW or
WAR involving audio in any window", `:752–753`, is about the DMA-side
sample DATA in chip RAM — corroboration for the inputs, not for the pair); the mixed pair exists only in `am_chipset_audio_output`'s result
for the sink, `am_bus.c:220–239`, and is no machine register — so a
producer running on
another core could deposit a pair up to that much late without a
machine-visible effect — the premise a Class D audio form would rest on,
stated here and not asserted as measured. The 64-clock grain is
Aminds-architectural; the queue's depth is a Platform Output convention
(C-AD1); Paula's per-period output is historical and is not what crosses.
[D, with the sizes as C]

### 3.4 The 68000 (R0487, Class A) — PRESERVED; B5 and B6 are its only HAL contacts bar the reset

The CPU's observation point is the next colour clock after each bus cycle
(R0487 §3, `:142–143`), its only unobservable window the gap between two
bus cycles of one instruction (R0487 §4, `:170–171`); the HAL reads its PC
per step (B5) and again every 5 s of machine time (B6, `guest.c:946`) and
never writes it — except through the /KBRST machine
reset of §3.1's carve-out (`main.c:2224–2225` → `am_machine_reset` →
`am_cpu_reset`, `am_machine.c:203`), which re-enters the CPU from its reset
vectors together with everything else. The governor's throttle wait between fields
(B3′) idles the whole machine, CPU included, which holds Amiga time and
changes no instruction's timing (ADR-0052 D1: time fidelity is the
machine's, the wait is outside it). Nothing here touches the CPU's Class A.
[D]

R0487 handed this release three items (`:448`): the grant cadence's cost
(§5.2) and the STOP-step loop's (§4) as costs the execution boundary would
meet, and the cross-core hand-off estimate (§5.3, "Release E measures
it", `:281–282`). The grant cadence's cost is met by nothing here: the
grant loop is inside `am_bus.c`, and no HAL boundary sits in it. **The
STOP loop is the HAL's own loop**: under STOP `am_machine_step` is one
colour clock (`am_machine.c:406`, `return am_bus_elapse(&machine->bus,
1u, …)`; R0487 `:183–185`, 99.2 % of the Kickstart screen's steps), so
B5's reads (`guest.c:826–850`, `:915`) run once per colour clock and B4's
drain (`:911–912`) once per 32 clocks — 67,611 iterations and ≈ 2,113
drains a frame on the Kickstart screen against 5,318 and ≈ 166 on the
demo (B5). R0487 measured the model's side of that step machinery at
15.6–19.1 % of host time (`:183–196`); the HAL's side — the loop body's
reads and the drain's three calls at that cadence — has no measurement in
the record, host or board (the ladder runs the 854-byte busy guest, whose 5.01 clocks a step —
`steps=26885971 cck=134784170`, `uart_rtf3_after.txt:200`, against STOP's
one clock, `am_machine.c:406` — show STOP steps are not all of them, and
not shown to be none; a mean of 5.01 bounds their share only against an
assumed non-STOP step length [D for the mean, I for any share]). It is entered with DTP-7 as the second unmade item: owner the
first release that instruments the Kickstart loop on the board, trigger
any candidate in G that touches the step cadence. The hand-off
measurement is **not made** either: §4.2 explains why it cannot be on the
platform as it stands. That is a residual R0487 did not expect; it is
entered in the track's register with the SMP Bring-Up release's Gate 4 as
owner and "a second core released from `boot.S`'s park loop" as the
reopening trigger.

### 3.5 Input — visible per field where the ratified rule says per scanline

Input's path is B4 (or B8) then B3: the drain polls UART0 every 32 steps
(≈ 166 to ≈ 2,113 times a field, by workload — B4), and the wait hook
polls it again on every platform spin (B8), and both post events into the keyboard and pointing models' queues (platform
data, not yet machine-visible); once per field `ks_field` ticks the
keyboard model by `AM_KS_FIELD_US` = 19,967 µs (`main.c:1263`, Amiga time
by construction — I-KB1) and presents the pointing model's phases, which
is when the CIA's serial seam and the ports' pins move. **ADR-0034 D2, a
ratified ADR, requires scanline-boundary visibility** ("the CIA model is
mutated solely at the event boundary, with scanline-boundary visibility",
`0034:131–133`); the shipped image realises it per field, which R0470
recorded for the keyboard as I-KB2 ("STANDS. The poll runs once per field, so a
keystroke is seen at most 19.967 ms after its byte lands",
`R0470…md:419`; the sentence predates R0474's move of the poll to the
drain — the visibility, not the poll, is what is per field now). **The
pointing family is different**: R0471 built its model onto the same field
hook and ADR-0034 Amendment A1 (ratified 2026-09-19, `0034:957`) ratifies
that cadence in so many words — item 9, "THE RE-ASSERTION CADENCE, IN
FIELDS … the model presents the full pin state of both ports on every
field tick" (`0034:726–732`) — so for the mouse and the switches the field
is a RATIFIED Aminds-architectural grain, not a coarsening. The keyboard's
constraint is **Aminds-architectural**: a coarsening of D2's rule by the
HAL's field hook, not historical (the real A500 keyboard is an external
MCU speaking serial to the CIA, `0034:85–87`, and the model re-quantises
every input to the scanline regardless of transport, `:72–75`) and not
execution (the models could be ticked per
line at the loop's own cost — the execution document's Sec. 10 proposes
the scanline for exactly this reason, but D2 already ratifies it). Recorded
here as the one place (the keyboard) the shipped image is coarser than its own ratified
model; whether to close it is a Platform Input matter, not this track's. [D, C]

### 3.6 Storage and the disk change (ADR-0059, R0479) — machine time stops; nothing temporal crosses

The write-through and the disk change run at stop points with machine time
not advancing (ADR-0059 D3; `main.c:2262–2266`, "a swap costs a card
stop"), so no machine ownership is involved. Two classes in one
mechanism: the write-through's cadence, within one field of a commit, is
Aminds-architectural (ADR-0059 A2, `:1346–1348`); the stop's duration is
execution — the card's latency is paid in wall time, the governor re-primes, and the
audio path's counters across the stops read `fifo_empty_drains=0
max_drain_gap_us=1397` (`R0484…/board_sitting_2026-09-22/capture1_workbench_keyboard.txt:7–8`):
the PWM FIFO was never found empty and the drain kept running through
the 157–175 ms stops that capture records (`:3`, "175391, then 156930") —
the mechanism is B8: `am_sd_rpi4.c:41–45`'s `sd_hook` runs `hal_wait_cb` on every
status poll and every block of the transfer, which is why `max_drain_gap_us`
reads 1,397 and not ≥ 175,000;
the 333 ms stop of the R0482 sitting (`PLATFORM_INPUT_MILESTONE_STATE.md:211`)
carries no drain instrumentation; what the ring held during a stop is not
instrumented — a 41 ms queue with the machine producing nothing must
empty across such a stop, so the drain's hold-last-sample path (`last`,
"the underrun hold", `am_audio_rpi4.h:98`; counted in `underruns`, `:103`)
is what the FIFO received — and nothing in these captures counts it:
`underruns` is not on the status line (`ks_on_status`, `main.c:1703` ff.,
prints none) [D, unmeasured; entered in DTP-7].
[M, board, the R0482 and `r0484-bench` sittings of 2026-09-22,
`PLATFORM_INPUT_MILESTONE_STATE.md:211`, `:216–217`]

### 3.7 The Copper, the sprites, the interrupts, the register paths (Class A) — untouched

None crosses a HAL boundary other than the machine reset of §3.1's
carve-out, which ends everything at once. The remaining coarse Class B
participants of R0490 (`:51–53`) — the CIAs, the disk, the serial port —
have their ownership likewise untouched, though the CIAs are contacted at
three sites: through the input models' seams (B3, §3.5), the
/KBRST reset, and B5's read-only per-step sample of CIA-A's PA1 pin
(`guest.c:915`);
no HAL consumer of Paula's serial exists in `src/hal/rpi4/` (only the
`offsetof` assert on `ser_per` at `main.c:229`), and the disk's medium crosses
only at B7's stop points. B6's 5 s read of DMACON, BPLCON0, COLOR00, the
disk counters and the drive's state (`guest.c:947–1010`) touches all of
them read-only and flushes nothing: they are struct reads, not
`am_chipset_custom_read` (`am_chipset.c:1070`) — the distinction that
matters for §3.1, where a DMACONR READ through the register path is flush
item 3 and a struct read of `dmacon` is not. [D]

### 3.8 The sinks' work inside the colour clock — the §8 E boundary that is execution

`enter_one_cck` calls `on_line` at `hpos == 0` (`am_bus.c:176–182`) and
`on_sample` at every 64th clock (`:220–239`) **synchronously**: no colour
clock advances while `fb_on_line` makes its 1,280 stores (640 woven) on
each of the 256 window lines and
the LUT lookups, or while the audio tap resamples and enqueues; and
`ks_field`'s flip round-trip and clean (B3) run the same way after the
step. The historical Denise fed the CRT and Paula the DACs without
stopping the bus; the machine model does not require the presentation to
be finished before the next clock either — the Display Representation is
complete at the line boundary and the sample at its clock, and nothing in
the machine reads what the sinks produce (§3.3). What serialises the
platform's work into machine time is therefore neither historical nor
Aminds-architectural: it is **execution** — one core does both, and the
sink call is the only place it can (`boot.S:24–32`). Its cost is measured:
the draw's 6, the audio's 3 — B2's synchronous tap AND B4's producer
between steps, undecomposed, so only part of it is in-clock — and the
governor's 3 after the step, of §2 [M, board, the busy guest]; on the
real workload those three parts are ≈ 8.3–9.1 % of speed and ≈ 33–41 % of
the headroom above real time — a lower bound on the HAL's share (§0's
reciprocal across R-PERF1's pre-R0483 board range, [I]) — a larger share
of headroom than the busy guest's 34 % at the range's minimum, about the
same as it at the maximum. The execution
document's Sec. 7 (a Core 1 presentation pipeline, `:762`) and Sec. 18.2
(`:1417`) exist to move exactly this work off the machine's core; that is
the SMP Bring-Up release's matter (Sec. 21.1), inside the track's
exclusions, and it is a Class C form for the PLATFORM's work, not for any
machine participant — the machine's temporal ownership is untouched by
where its lines are drawn, which is why this section is a §8 E disclosure
and not a finding against the HAL's preservation verdict.

## 4. The execution environment, and what it does to Class C/D

### 4.1 What runs where [C, D]

`boot.S:24–32`: every core but 0 branches into `park_loop: wfe / b
park_loop` with no release-address check — an SEV returns it to the same
loop. The execution document's Sec. 21.1 (`:1619–1622`) states the rest of
the substrate's absence — no `VBAR_EL1` on any core, DAIF masked
(`boot.S:88–90`), no interrupt controller configured — and owns changing it.
**Aminds runs on one core.** The three parked cores are an execution
resource that exists and is unused; they are not a boundary the machine
model can cross today.

### 4.2 The join latency [H], and where it can be measured

R0490's F-D7 left every Class C/D form a hypothesis on one unmeasured
number: the latency of handing a run to another core and joining its result
before the observer's clock — the smallest measured margin being the beam
race's 8 clocks ≈ 2.26 µs, and R0487 §5.3's [E] for an A72 cross-core
hand-off 40–200 ns a round trip. **That number cannot be measured on this
platform as it stands without a `src/` change:** running any code on a
second core needs `boot.S`'s park loop given a release address — a change
to the boot path — which this track's exclusions forbid ("no SMP
infrastructure", state file §5, brief §21) [I: a bare latency probe would
take no exceptions and so needs no vector table; the full stack, vectors
and coherency setting are the SMP Bring-Up release's SCOPE (Sec. 21.1),
not a probe's minimum — but the probe still needs the boot change]. Release
H can therefore state the bound's ORDER from the architecture (an [E], as
R0487 did) but not measure it; the measurement belongs to the SMP Bring-Up
release's own Gate 4 — a release with Francesco's trigger (Sec. 21.1),
inside the track's exclusions. This is an **execution** constraint, stated
as such: the historical and Aminds models permit the D form (R0490 §3.5's
flush set is complete under P1), the platform's present configuration does
not run it.

### 4.3 The authority rule, and the shape a Class D run would have to take — with its two tensions [D]

The execution document (proposed, not ratified) constrains the shape
twice. **Sec. 6** forbids a worker from independently advancing machine TIME
(`:662`): it receives an Immutable Work Description and returns Derived
Output (`:666`, `:670`), never becoming an alternative authority (`:708`);
that anything crossing back passes a deterministic event boundary is
Sec. 10's rule (`:965`; its `:998–1005` queue, whose "consumer is Core 0",
`:1003`, is the PROPOSED external-event queue, not a compute worker's
output).
**Sec. 6.1** adds: *"Core 0 never waits for a worker … A worker that misses
its deadline degrades output; it must be structurally impossible for it to
degrade history"* (`:713–720`). **Sec. 10** requires every event crossing
from a secondary core into the authoritative domain to pass a deterministic
event boundary (`:965`), and proposes scanline visibility for external
events (`:1001–1007`).

A deferred blitter run on a worker would be: inputs frozen at hand-off
(R0490 §3.5's list, `:704–708` — the registers, the source words at their
slots, the run's own earlier writes, the obtained-slot sequence; R0486 P1
is the exactness rule that makes the capture sufficient), the worker computing the D words, **Core 0 landing them in chip
RAM at the flush clock**. Two tensions, named rather than resolved:

1. **Against Sec. 6.1.** At the flush clock Core 0 needs the result; if the
   worker has not delivered, Core 0 must not wait. The only shape that
   satisfies both the flush and Sec. 6.1 is **compute-or-adopt**: Core 0
   adopts the worker's result if it is present at the flush clock and
   otherwise computes the run itself — the same-core Class B path, which
   is exact by construction. Output never degrades, history never depends
   on the worker's timing; the worker's contribution is time saved when it
   is early, nothing when it is late. That is the D form ("parallel when
   the margin allows, same-core when it does not") made concrete, and it
   means the D form is never cheaper than B in the worst case and pays a
   hand-off in every case — G's cost question.
2. **Against Sec. 10.** The D words are derived output crossing into the
   authoritative domain, so Sec. 10 applies; the flush clock is a defined,
   deterministic, clock-stamped machine boundary, but it is NOT Sec. 10's
   proposed scanline boundary. Either Sec. 10's rule is read as governing
   EXTERNAL events (input, platform notifications — its own examples) and
   the flush is an internal boundary of the machine's own making, or the
   D form conflicts with it. That reading is the execution document's
   authors' to make when its ADR is authored (Sec. "Status: The ADR");
   here it is an open point handed to G and I.

Under compute-or-adopt the worker never writes chip RAM and never advances
time; whether that is "derived work in Sec. 6's sense" is therefore a
question about the definition, not the mechanism. **Aminds-architectural
constraint** (Sec. 6/6.1/10, proposed), compatible with the D form under
the shape above and not otherwise.

### 4.4 Shared state, synchronisation, memory (brief §8 A–D, F) — as they stand [D, C]

- **Shared state today:** one `am_machine_t`, 1,333,048 bytes today (`main.c:188`'s
  `_Static_assert`) [C] — 1,310,928 at R0398 is the figure the execution
  document's Sec. 6 snapshot argument uses (`:673`), owned by Core 0, read by the sinks on Core 0; the
  framebuffer (640 × 512 × 4 × 2 halves — the GPU's scan-out reads it, the
  one consumer on another agent, coherent by the explicit clean at each
  present, ADR-0052 A1.1); the audio output queue (the 4,096-pair ring
  Core 0 writes and the drain reads, the DMA chain's segments the drain
  writes and the DMA engine reads — coherent by R0454's segment
  discipline); the console's transmit ring (`uart0.c:112–118`) — Core 0 writes it
  and Core 0 drains it into the PL011's own FIFO — at B4 (`main.c:1961`),
  on every `uart0_putc` (`uart0.c:210`) and in uart0's own stall and flush
  loops (`:199`, `:217`, two of B8's spin sites; `hal_wait_cb` itself does
  not drain it) — `uart0_tx_drain`, `uart0.c:174–183`: NO second agent, listed for
  completeness and not as shared state; the diskette medium `g_disk_medium` (`main.c:1274`, handed to
  the drive model at `:1621` — the model writes decoded tracks into it,
  the HAL reads it every field against `g_disk_shadow`, `:1399`, `:1983`,
  `:2003`; `AM_STORAGE_DD_BYTES` = 901,120 bytes each,
  `am_storage_rpi4.h:40`). No CPU-to-CPU shared state exists.
- **Synchronisation points today:** the flip's clean and mailbox
  round-trip (B3), the status line's health mailbox round-trip (B6), the
  segment hand-off to the DMA chain (B4), the storage and disk-change stops
  (B7) — each measured or bounded by its release except B6's health
  round-trip, whose only proxy in the record is R0447's flip round-trip,
  "up to 1,846 µs" (`main.c:2785–2786`); none a lock: there is one
  core. The governor's throttle wait is a polling loop (`main.c:1136–1147`) and
  is the idle that holds time (ADR-0052 D1's pacing law).
- **Memory behaviour** [M, board, for the PMU figure]: **the board** is
  compute-bound inside L1 — in the same sitting as §2's ladder its PMU
  reads `ipc_x100=203` with an L1 miss rate that rounds to zero per 1,000
  instructions (`l1i_refill=306`, `l1d_refill=4310` over 35.1 G
  instructions retired; `uart_rtf3_after.txt:88–92`) **on the R0375 stage
  of the standard image** — the 547-byte timed guest with no sink
  attached, the PMU block printed once, immediately after that run
  (ADR-0057 D2's instrument, D6 item 0's convention, `0057:250–254`; the placement `main.c:562–564`). The R-PO ladder is a different stage
  with a different guest binary (`k_guest_image_busy`, 854 bytes) and
  prints no PMU; the evaluation that R0485 `:293–294` and
  `host_profile_after_r0484.md:9–10` cite
  (`2026-09-21_performance_evaluation.md:27–28`) quotes `ipc=1.90`
  without naming a run — six R0375-stage readings print `ipc_x100=190`
  with both miss fields 0 (the three R0463 boot-2 attempts of 2026-09-16,
  e.g. `R0463…/gate4_board/uart_boot2_attempt3_written.txt:77–78`,
  `l1d_refill=157`, and three R0460 boots of 2026-09-12); which one the
  evaluation used is not recorded [I];
  across the record's R0375-stage readings (swept: every `.txt`/`.log`
  under `releases/`) `ipc_x100` spans 190–204 and `l1d_refill`
  149–746,825 — the outlier is R0466's boot 2
  (`R0466…/docs/evidence/uart_board_boot2.txt:115–116`, `l1d_refill=746825`,
  printed `l1d_miss_per_1k_x100=2`); the per-1,000-instruction rate rounds
  to zero in every reading including that one (746,825 / 35.0 G × 1,000 =
  0.021), the printed field is 0 everywhere else [I:
  two transfers of the L1 property — from the R0375 guest to the ladder's
  busy guest, and to the Kickstart workload; neither measured]; the host→board ratio is ≈ 5.2 (range 5.0–5.4, R0485
  `:293`). The four A72 cores share the L2
  and the DRAM controller, and the VideoCore shares DRAM with all of them
  (the execution document, `:1819–1823`); a Class D form would put the
  run's inputs and outputs on that shared path with a coherency protocol
  Sec. 13 assigns to the SMP release — cost unmeasured, owner named. The
  L2 is 1 MB for the A72 cluster, stated three times in this repository
  (swept `*.md`; a fourth hit, `research/RealTime_Fidelity_Recovery/PROMPT_2_Performance_Fidelity.md:151`,
  says "the same shared L2" without a size — not a statement of it): two review artefacts (`R0440…/gate2_review_attempt2.md:678`,
  `R0365…/gate2_review_pass1.md:34`) and one Gate 0 record
  (`R0442…/docs/research_gate0.md:110`); the one datasheet quotation,
  ADR-0048 `:73`'s NOTE that "the 1 MB system L2 is used primarily by the
  GPU", is pinned by that ADR to the VideoCore's caches, not the ARM's
  (`:79–80`) — quoted with that provenance.
- **Core-local resources:** each core has its own L1 (the board's L1 residency is
  a per-core property of Core 0's run) and pipeline; L2 and DRAM are
  shared (`:1819–1823`); the GPU and the DMA engines are further agents on
  the same DRAM. A worker's run would compete for the substrate the
  display's scan-out and the audio DMA already use — Sec. 23's
  interference measurement exists for that.

None of this is measured for a multi-core form because none runs; it is
listed so that F and G do not invent it.

## 5. What this establishes, and what it does not

Establishes [D, C]: the eleven HAL boundaries (B1, B1′, B2, B3, B3′, B4–B9) and their
cadences at the code; their three-way classification (the line Aminds-architectural and
model-side, the field wrap and the sample Aminds-architectural,
sink-gated — `am_bus.c:176`, `:220`; the field Aminds-architectural
for the flip — a Platform Output convention — for input and for the
write-through's cadence; the drain, the throttle-wait producer, the wait hook, the
step, the status line, the stops' duration and the bring-up stages
execution). Establishes [D]: two §8 E boundaries, documented separately —
the keyboard's per-field visibility (§3.5) and the sinks' work inside the colour
clock (§3.8, execution: the draw's 6 inside the clock, the audio's 3 —
the tap plus B4's producer, undecomposed — and the governor's 3 after the
step, its measured cost). Establishes [M, board]: the
draw, audio and pacing cost on the busy guest, 12 of 135 capacity points,
split 6/3/3 (R0467's ladder, 2026-09-17, the standard image's R-PO stage —
not the whole HAL). Establishes [D]: the HAL preserves
every ownership A–D found and limits none — the blitter's Class B run
crosses no HAL boundary except the /KBRST reset's flush item 8 (§3.1); Denise's line ceiling is the model's (ADR-0037 D5,
ADR-0054 D1), carried to F/G as such; the audio's output queue is ≈ 41 ms
of OUTPUT slack with no production slack at the sample, its flush item 6
(reset) under the same carve-out (§3.3); the CPU's Class A is untouched
bar that same reset (§3.4). Establishes [D]: the keyboard is visible per field where ADR-0034
D2 ratifies per scanline (R0470 I-KB2), an Aminds-architectural
coarsening, disclosed — one of the two §8 E boundaries; the pointing
family's field cadence is ratified (ADR-0034 A1 item 9). Establishes [D]: the
64-clock cadence is Aminds-architectural (ADR-0046 D2), against R0490's
reading, recorded in the register. Establishes: R0487's hand-off
measurement is not made here (a residual, owner and trigger named). Establishes [C, `boot.S:24–32`]: one core runs Aminds; [I]: the join
latency cannot be measured without a `src/` change the track excludes — Release
H's measurement is conditional on the SMP Bring-Up release. Establishes
[D]: the D form's only shape under Sec. 6.1 is compute-or-adopt, and its
standing under Sec. 10 is open.

Does not establish: any board figure of its own (all cited from earlier
captures); the cost of the D form's join or its coherency protocol
(unmeasurable today); whether a band- or field-granular Display
Representation would pay (a machine-model question, F/G); the input
latency's actual distribution on the board (the per-field tick is its
ceiling).

Hands to **F** (the graph: the eleven boundaries are its platform-side
nodes; Denise's line ceiling a model-side edge; the join of §4.3 its one
cross-core edge, owner named), **G** (the candidates: the same-core B forms
need nothing from the HAL; the D forms need the SMP release first and take
the compute-or-adopt shape), **H** (the join latency: an [E] from the
architecture now, a Gate 4 measurement of the SMP release later; the
adversarial cases), and **I** (the decision: whether V0.2 opens the SMP
Bring-Up release — Francesco's).
