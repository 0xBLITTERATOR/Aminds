R0565 GATE 1 - ITEM 4: WHAT 313-LINE NON-INTERLACED FIELDS DO TO THE BOARD'S PACING AND PRESENTATION
2026-11-22. Opus 5.5. Read-only reading of the worktree r0565-gate0 (main with R0563 merged, 79689ce4) and
of the board captures in /home/francesco/projects/Aminds/logs (read, not copied). No board, no build.
Status: RATIFIED 2026-11-22 by his advance words (risposte.md); text at commit 242f8c21 (unchanged by Gate 2 attempt 2; restamped with the release's texts) (unchanged by the Gate 2 rework of attempt 1, which agreed with its conclusion; first ratified text eb8c6adf).
Labels: [established] read in the code or a capture at the cited place; [inferred] reasoned from it.

The question (Gate 0, t3_goldens_cost.md section 5, "GATE 1 ITEM"): under G (ADR-0040 A1), every field after
Kickstart's VPOSW write at field 105 is LONG with LACE clear: 313 lines instead of 312. What does that do to
real-time pacing on the board, rule L, the flip on core 2 against the 50 Hz scan-out, and the audio rate?

=====================================================================================================
0. THE NUMBERS
=====================================================================================================
[established] AM_TIMING_CCK_HZ_PAL = 3,546,895 (include/aminds/am_timing.h:58); a PAL line is 227 CCK
(AM_TIMING_LINE_CCK_SHORT, am_timing.h:111); the field is base + lof lines (src/machine/am_timing.c:80).
  line                227 CCK      = 63.9996 us   (unchanged by G)
  short field (312)   70,824 CCK   = 19,967.6 us  = 50.0804 Hz   (AM_TIMING_CCK_PER_FRAME_PAL, am_timing.h:115)
  long field (313)    71,051 CCK   = 20,031.6 us  = 49.9204 Hz
  Paula's output pairs per field (one pair per 64 CCK, src/hal/rpi4/am_audio_rpi4.c:120-121):
                      1,106.6 (312)  ->  1,110.2 (313)
  fields per 5 s status window (KS_STATUS_CCK, src/hal/rpi4/guest.c:758-759):
                      250.4 (312)    ->  249.6 (313)
[established] The display: config.txt hdmi_mode=31 (1080p50, src/hal/rpi4/config.txt, R0554); the flip
core's anchor on the board reads "[R0546] flip core: anchored period_us=20000" (logs/r0564_c1_f_spooky.log,
R0564's sitting, the shipped flip image). So the scan-out is 50.000 Hz to the microsecond printed.

=====================================================================================================
1. HOW THE BOARD PACES EMULATED TIME AGAINST WALL TIME
=====================================================================================================
[established] The governor's deadline is derived from the machine's TOTAL elapsed colour clocks, never from
a per-field constant:
    gov_deadline(cck_now) = t0 + (cck_now - cck0) * CNTFRQ / AM_TIMING_CCK_HZ_PAL
(src/hal/rpi4/main.c:1285-1294). Its comment states the property this question needs: "The per-field
deadline is derived from the model's TOTAL elapsed CCK (cck_now - cck0), so it self-corrects and needs no
fixed CCK-per-field constant (PAL long/short fields differ - ADR-0040)" (main.c:1126-1128).
[established] The deadline is evaluated once per field, at the field's close: ks_field calls
gov_field_at(g_pres_log.field_lace, g_pres_log.field_lof, g_machine.timing.cck) (main.c:3269); gov_field_at
reads the lead, then busy-waits the generic timer to the deadline, draining audio while it waits
(main.c:1525-1576).
[inferred] Consequence: a 313-line field's deadline is simply 227 CCK (64.0 us) later than a 312-line field's
would be. The per-LINE budget is unchanged (64.0 us of wall time per 227 CCK, because the rate is CCK/s);
only the per-FIELD budget grows by one line, and the work it buys is one more line (312, in the vertical
blank). Nothing in the governor assumes 312.
[established] The status line's `ratio` is Amiga time over wall time per 5 s window in CCK
(guest.c:1233-1241): unaffected.
Constants that assume 312 lines or 50.08 Hz (grep of src/hal/rpi4 and include/aminds for 312, 313, 50.08,
49.92, 19967, 70824, 1106/1107, 227*312):
  a) AM_KS_FIELD_US = 19967 (main.c:1694-1717), "ONE PAL FRAME ... DERIVED ... AM_TIMING_CCK_PER_FRAME_PAL /
     AM_TIMING_CCK_HZ_PAL = 70824 / 3546895 s = 19967 us". Uses:
       - the keyboard model's service interval, am_input_port_boundary(..., 1, AM_KS_FIELD_US) (main.c:3303;
         include/aminds/am_input_port.h:19, "if field_closed: am_kbd_model_tick(kbd, field_us)");
       - the "a stop of one field or more re-anchors" thresholds: am_disk_io_init's long_stop_us
         (main.c:2061, src/hal/am_disk_io.c:32-33), ks_persist (main.c:2847), the swap insert (main.c:3027),
         the hash image's reprime (main.c:2455, board_hash.c:157);
       - the host side uses the same value: tools/refexport/refexport.c:37 RX_FIELD_US 19967u "the HAL's own
         field period for the keyboard tick".
     [inferred] Under G the keyboard model's clock advances 19,967 us per field that lasts 20,031.6 us of Amiga
     time: it runs 0.32 % slow against Amiga time. Its only time constant is the 143 ms handshake resync
     (main.c:1713-1716); it fires at about 143.5 ms of Amiga time instead of 143. Host and board use the same
     constant, so the Oracle and two-run determinism are untouched. The re-anchor thresholds are wall-time
     thresholds of "about a field": a 64 us difference is immaterial. The derivation text becomes inexact
     after field 105: ANNOTATION, not code (changing the value would change the keyboard model's timing on
     host and board and is not needed by any title).
  b) the comment "UART0 was drained 50.08 times a second" (main.c:2784): history of R0474 (the drain has run
     at the audio producer's cadence since); ANNOTATION only.
  c) the disk-swap floor assertion (main.c:2067) divides by AM_TIMING_CCK_PER_FRAME_PAL (the short field):
     with longer fields fewer fields cover the longest DMA write, so the asserted floor stays conservative.
     No change.
  d) include/aminds/am_pointing_model.h:79-84: the cap of 128 counts per axis per field is derived "at this
     project's PAL field period (AM_KS_FIELD_US = 19967 us)". [inferred] The cap's real meaning is "what the
     guest's 8-bit counter can distinguish between two reads" (same block, :86-90), i.e. per read, which is
     per field whatever its length; at 20,031.6 us the derived speed is 31.95 in/s instead of 32.05. The cap
     stays 128: ANNOTATION only.
  e) board_hash.c:41-42 "a field is 312 or 313 lines" (the partition headroom): already true. No change.
  f) AM_AUDIO_RS_WINDOW_SETTLE_FIELDS = 250 (am_audio_rs_window.h:50-52, "the from-5 s statistics"): 250
     fields are 5.008 s instead of 4.992 s. ANNOTATION only (it is an instrument's settle, not a rule).

=====================================================================================================
2. RULE L AND THE LINE BUDGET
=====================================================================================================
[established] Rule L (R0558, releases/R0558_Spooky_Core0/tests/target/rule_l_reader.py:3-10): in EVERY 5 s
window, lead_min_us >= -5000, ratio = 100, throttled = 0. A window is one status line (one t).
[established] The lead is "the deadline minus now, signed microseconds, negative when the field overran",
read once per field immediately after the present (main.c:1531-1545), and folded into the window's minimum
(am_audio_rpi4_field_lead, am_audio_rpi4.c:821-827; printed main.c:2523-2532).
[established] The window is 5 s of AMIGA time (KS_STATUS_CCK = 5 x AM_TIMING_CCK_HZ_PAL, guest.c:758-759),
not a number of fields.
[inferred] So under G: (i) the window definition does not move (5 s of CCK); it holds 249.6 fields instead of
250.4 (the printed "aw: fields=" alternates 249/250 instead of 250/251 - today's captures read 250 and 251,
e.g. logs/r0564_c1_f_spooky.log: 45 x 250, 30 x 251); the reader does not test the count (rule_l_reader.py
:18-30). (ii) the lead is an ABSOLUTE measure (deadline from total CCK), so a longer field does not shift it:
the lead at a field's close is the cumulative wall-time position of the machine against real time, sampled
one line later per field. (iii) the per-line budget (64.0 us, and the K probe's per-line edge BCK_NB_EDGE =
96,450 cycles, board_cores.h:78) is unchanged. The one extra line per field is line 312, in the vertical
blank (no bitplane DMA, outside the presented window lines 44..299, section 3): it costs about what any
other blank line costs and comes with its own 64 us. Pacing therefore does NOT move rule L's margin; what
can move it is the code shape of the corrections (D in enter_one_cck, C and G in am_memory_read16/write16:
Gate 0 t3 section 5), which is why D-A3.8's Spooky Town row stays mandatory.

=====================================================================================================
3. THE FLIP ON CORE 2 AGAINST THE 50 Hz SCAN-OUT; THE PRESENTED AREA
=====================================================================================================
[established] The flip worker (src/hal/rpi4/smp_flip_worker_main.c:7-19, 355-412): anchored on the firmware's
vsync tag (period gated to [19.5, 20.5] ms, :52; 20,000 us configured, :54), it spins to each target
T = base + kP + phi and takes the NEWEST publication; if none is new it counts a repeat, if several were
published since the last take the older ones are dropped (smp_flip_cells.h:125-128: `frep++` when head ==
tail, `fdrop += h - 1 - tail`). The display is never torn by the field rate: a flip is posted only at a
target (the vsync), whatever the field rate.
[inferred] The beat. Today (312 lines) fields arrive at 50.0804 Hz against 50.000 Hz: one surplus field every
1/0.0804 = 12.4 s, i.e. one DROPPED field (fdrop) per 12.4 s. Under G (313 lines) fields arrive at 49.9204 Hz:
one vsync every 1/0.0796 = 12.6 s finds no new field and REPEATS the previous one (frep). Same magnitude,
opposite sign: a one-field hitch on scrolling every ~12.5 s, as today, now a 40 ms hold instead of a 20 ms
skip. The flip core's period, anchor and hold rules (D4.5's hold of reply + 2P + m) are display-period
quantities and do not change.
[established] For scale, today's counters already carry far more than the beat: logs/r0564_c1_f_spooky.log
t = 380 s reads cdrop=439 fdrop=54 frep=440 fskip=0; R0546's sitting (b2) recorded cdrop + fdrop + frep at
4.6-13 % of cuts (releases/R0546_Flip_Core/docs/gate4_sitting_b2_evidence/flip_sitting_rule_py.out:12-17).
[inferred] The beat's ~30 events in 380 s move from fdrop to frep; it is not a new effect and not
separately visible against the existing counts. The R0510-B fallback path (no flip core; main.c:1141-1234)
behaves the same way: a vsync with nothing pending simply posts nothing (vs_poll returns at
`!g_vs.pending`, main.c:1228), and its "replaced" counter (one field in ~600 at 50.08 Hz, main.c:1164-1167)
falls to about zero.
[established] Presented area: fb_on_line drops every line outside AM_CHIPSET_PAL_STD_WINDOW (lines
44..299, include/aminds/am_chipset.h:1420; am_fb_rpi4.c:944-950), so line 312 is never drawn, and the
672 x 512 rectangle (R0550, ADR-0058 A3) is unchanged.
[established] The field parity: am_fb_rpi4_set_field sets field_parity = 0 for LOF = 1 (am_fb_rpi4.c:1340),
and with LACE clear neither row rule reads it - the line is doubled to rows 2(vpos-44) and +1 (am_fb_rpi4.c:951,
"woven ? field_parity : 0"; the menu panel likewise, :1077). The present gate is `!lace || lof` (main.c:1441;
ks_cut main.c:2173): with LACE clear every field flips/cuts, whatever LOF. So a LONG non-interlaced field
takes exactly the LACE-clear path a short one takes today. No change.

=====================================================================================================
4. THE AUDIO RATE
=====================================================================================================
[established] The bus publishes one stereo pair every 64 CCK = 55,420.23 pairs/s of Amiga time; the PWM
drains 27 MHz / 487 = 55,441.5 pairs/s, +0.038 % (am_audio_rpi4.c:118-146, C-AO-R1). The ring (4,096,
TARGET_FILL 2,304, am_audio_rpi4.h:55, 78) is steered by a resampler whose step is set once per field by a
proportional controller, +-2 % at a full or empty ring (am_audio_rpi4_elastic_field, am_audio_rpi4.c:785-817;
rs_take :170-190, continuous: "never a dropped or repeated sample").
[inferred] Neither rate depends on the field: production is per 64 CCK and the machine is paced per CCK
(section 1), so 55,420.23 pairs/s of wall time hold under G; the 21 pairs/s residual is unchanged. What
changes: the controller samples 49.92 times a second instead of 50.08 (its loop gain per second -0.32 %,
immaterial against a +-2 % authority that corrects a 0.038 % mismatch), and each field carries 1,110.2 pairs
instead of 1,106.6. No underrun or overrun risk follows from G. The governor's drain-while-waiting
(main.c:1554-1565) and the 32-step drain (ks_drain, main.c:2800-2823) are per step, not per field.

=====================================================================================================
5. THE INTERLACE PRECEDENT
=====================================================================================================
[established] The machine already makes 313-line fields: the field is base + lof (am_timing.c:68-80), and with
LACE set the flop toggles at the wrap (am_timing.c:195; G2 removes only the forcing to 0 when LACE is clear).
Line 312 is already modelled in the chipset (am_chipset.c:4029-4031, VPOSR's V8; :5066-5067, VSTOP in a long
field; am_chipset.h:2817, :4069). On the HAL side every consumer of LOF is a LACE path (section 3) or a count
that already admits 313 (board_hash.c:41-42). [inferred] A non-interlaced long field uses the LACE-clear
presentation path and the machine's long-field timing path, both of which exist and are exercised today
(the latter by interlaced titles); the combination - LACE clear with LOF = 1 - is new only in that no field
reached it before, and no HAL code branches on that combination.

=====================================================================================================
6. FIELD-PACED WORK IN main.c
=====================================================================================================
[established]
- ks_field: the governor first (present, lead, wait), then the input port's boundary with AM_KS_FIELD_US
  (main.c:3266-3303; ordering main.c:2760-2764). Field-cadenced, not wall-cadenced: one call per field
  whatever its length. Covered in 1(a).
- The input drain runs every 32 steps (ks_drain, main.c:2800-2823), not per field (R0474, main.c:2784-2798).
- The flip core's watch counts "publications unconsumed over 50 fields" (fstall, main.c:1300-1306) and
  VS_RESYNC_FIELDS = 50 (main.c:1175): counts of fields, about 1 s either way; no rule.
- The disk menu (R0564) latches its panel inside the present gate (main.c:1461-1463, 2175-2177): per
  presentation unit, LACE-clear path, unchanged.
- Denise's record queue (ADR-0085, Manifest v2.2) and the presentation log (include/aminds/am_present.h:
  60-93) are line rings with inline drains, not sized to a field; one more record per field.
- The board Oracle (board_compare on the H image) compares the board's per-field digests with a host run
  of the same machine: both run G, so the comparison is like for like; the host goldens it is read
  against are the regenerated ones (Gate 0 t3 section 4).
[inferred] Nothing in main.c counts fields against wall time; every wall-time comparison goes through
gov_deadline's CCK arithmetic.

=====================================================================================================
7. CONCLUSION
=====================================================================================================
- src/hal changes needed for G: NONE. The governor paces by total CCK (main.c:1285-1294), rule L's window is
  5 s of CCK, the audio rates are per 64 CCK, the presentation's LACE-clear path ignores LOF, and line 312
  is outside the presented window.
- Annotations only (frozen text is annotated, not rewritten; Gate 3 adds them in the release's commit):
  main.c:1694-1717 (AM_KS_FIELD_US's derivation is the short field's: after Kickstart's VPOSW write the
  field is 20,031.6 us, the keyboard tick 0.32 % slow, host and board alike, kept by the smallest correct
  change); main.c:2784 ("50.08"); main.c:1164-1167 (the "one field in ~600" replacement beat becomes a
  repeat beat at 49.92 Hz); am_pointing_model.h:79-84 (the 128 cap is per read); am_audio_rs_window.h:50
  (250 fields = 5.008 s). A register row is proposed for AM_KS_FIELD_US/RX_FIELD_US (the keyboard
  model's field interval is the short field's; trigger: a title whose keyboard handshake timing depends
  on the 0.32 %, or a decision to derive it from the field actually closed).
- What the board sitting row must check (sitting_plan.md rows 1 and 2):
  row 1, Spooky Town: rule L as restated (lead_min_us >= -5000, ratio = 100, throttled = 0 in every window);
    the pacing analysis predicts no change of margin from G itself, so a failure there points at the
    corrections' code shape (D-A3.8), not at the 313-line field.
  row 2, Workbench 1.3 board Oracle: PASS against the host run; and on the status line, after t = 5 s,
    "aw: fields=" 249 or 250 (not 250 or 251) - the board's own evidence that the fields are 313 lines -
    with ratio = 100 and the flip block's frep rising by about one per 12.6 s beyond its usual count
    (recorded, not judged); picture stable, sound continuous, as the plan says.
