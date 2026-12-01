/*
 * usbp_scn_b.inc - R0574 Gate 3, T-PTR scenarios, part B: the room tests and the floor's threshold (MJ-8.5, section 21 N-3), the pending slot (MJ-8.10), the held pipes, the edge groups
 * (FP11), DEAD and the stage guard (MJ-8.4, MJ-8.8), the three tenants together (T-CELLS-P's interleavings), the removal paths, the shared publisher called directly (MJ-8.3), and
 * T-PTR-PRE: core 0 reading nothing until a scripted kbd_input_init (R0573 N-8) with the mouse's floor filling the ring (N-3, scenarios A-G and the three other orders).
 * Free space while core 0 reads nothing is 2 mod 5 (every group is whole 5-byte frames, rd 0; usb_cells.h USB_KBW_N 512 = 102 frames and 2 bytes): 502, ..., 22, 17, 12, 7, 2.
 * The ring levels of the spec's list "0 to 14 bytes and above" are therefore the reachable ones: 2, 7, 12 (below the mouse report's 15) and 17, 22 (above); the filler frames are valid
 * PTR_DX(0) frames with the packetizer's own SEQ, which move nothing in the bridge or the model; scenarios that use them call wire_checks_x(0) (IP1 does not hold over fillers).
 */

/* ---- scripting aids ----------------------------------------------------------------------------------------------------------------------------------------------------- */
static uint32_t fe_last; static int fe_primed;
static void fe_reset(void) { fe_last = 0u; fe_primed = 0; }
static int floor_emitted(void)           /* true on the step after the mouse's floor frame count CHANGED: the next floor is 8 ms (about 100 worker steps) away */
{
    uint32_t f = PT(TP_FLOOR);
    int r = fe_primed && f != fe_last;
    fe_last = f; fe_primed = 1;
    return r;
}
static uint32_t snap_wr, snap_seq, snap_rep, snap_floor, snap_stat, snap_room, snap_park, snap_defer;
static void snap(void)
{
    snap_wr = fk_cells()->kbw.wr; snap_seq = S.kb.pk.seq; snap_rep = PT(TP_REP); snap_floor = PT(TP_FLOOR); snap_stat = PT(TP_STAT); snap_room = room(); snap_park = PT(TP_PARK); snap_defer = PT(TP_DEFER);
}
static void to22(void) { prefill_to(22u); snap(); }
static void to17(void) { prefill_to(17u); snap(); }
static void to12(void) { prefill_to(12u); snap(); }
static void to7(void)  { prefill_to(7u);  snap(); }
static void to2(void)  { prefill_to(2u);  snap(); }

/* ---- N-3: the floor's and the repeat's threshold 15 (MJ-8.5 (c), (d)): the ring stalls at 12; each level of the list ---------------------------------------------------------- */
static uint32_t end_floor, end_stat, end_room, end_defer, fl_after, rm_after;
static void snap_end(void) { end_floor = PT(TP_FLOOR); end_stat = PT(TP_STAT); end_room = room(); end_defer = PT(TP_DEFER); }
static void floor_level(void (*prefill)(void), uint32_t want_room, uint32_t want_floor_delta)
{
    fu_scenario_t sc;
    step_t st[] = { DRAIN(0, 0), WAIT(floor_emitted), FN(0, prefill), FN(2300, snap_end) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.run_ms = 5000; fe_reset(); run(&sc, st, NSTEP(st));
    fl_after = PT(TP_FLOOR); rm_after = room();                  /* read BEFORE wire_checks_x: its finish_drain empties the ring (core 0 is live at the end of the run) */
    wire_checks_x(0);
    CHK(end_room == want_room, "ring room %u after 2.3 s with nothing drained (want %u: the stall of N-3)", end_room, want_room);
    CHK(end_floor - snap_floor == want_floor_delta, "floor frames after the prefill: %u (want %u)", end_floor - snap_floor, want_floor_delta);
    CHK(end_stat == snap_stat && snap_stat == 0u, "pt_stat %u at the stall (want 0: no repeat while free < 15, MJ-8.5 (d))", end_stat);
    CHK(fl_after == end_floor && rm_after == end_room, "the floor moved after the stall was reached: %u -> %u (room %u -> %u)", end_floor, fl_after, end_room, rm_after);
    CHK(end_defer > snap_defer, "pt_defer %u -> %u: the floor was never deferred", snap_defer, end_defer);
    CHK(PT(TP_DROP) == 0u && PT(TP_LOST) == 0u, "drop %u lost %u", PT(TP_DROP), PT(TP_LOST));
}
static void scn_floor_level_22(void) { floor_level(to22, 12u, 2u); }
static void scn_floor_level_17(void) { floor_level(to17, 12u, 1u); }
static void scn_floor_level_12(void) { floor_level(to12, 12u, 0u); }
static void scn_floor_level_7(void)  { floor_level(to7, 7u, 0u); }
static void scn_floor_level_2(void)  { floor_level(to2, 2u, 0u); }

/* the stall is left when core 0 drains: the floor and the repeat both resume, in order, with no SEQ gap (FP10's resume) */
static uint32_t stat_stalled, room_stalled;
static void sample_stall(void) { stat_stalled = PT(TP_STAT); room_stalled = room(); }
static void scn_stall_resume(void)
{
    fu_scenario_t sc;
    step_t st[] = { DRAIN(0, 0), WAIT(floor_emitted), FN(0, to12), FN(2200, sample_stall), DRAIN(2300, 1) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.run_ms = 6000; fe_reset(); run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(room_stalled == 12u && stat_stalled == 0u, "at the end of the stall: room %u pt_stat %u (want 12, 0)", room_stalled, stat_stalled);
    CHK(PT(TP_STAT) >= 1u, "the repeat did not resume after the drain (pt_stat %u)", PT(TP_STAT));
    CHK(PT(TP_FLOOR) > snap_floor + 20u, "the floor did not resume (%u frames after the stall)", PT(TP_FLOOR) - snap_floor);
    CHK(br.seq_gaps == 0u && br.bad_frame == 0u, "gaps %u bad %u after the resume", br.seq_gaps, br.bad_frame);
    CHK(PT(TP_DROP) == 0u && PT(TP_LOST) == 0u && PT(TP_PARK) == 0u, "drop %u lost %u park %u", PT(TP_DROP), PT(TP_LOST), PT(TP_PARK));
}

/* each of the floor's and the repeat's tests reads free for itself (MJ-8.5, N-3 (1)): both due in ONE tick at free 17: the floor emits (17 to 12), the repeat must not */
static uint32_t post_room, post_stat, post_floor, pre_floor_c;
static void make_due(void) { pre_floor_c = PT(TP_FLOOR); PTS_SET_DUE(); }
static void post_due(void) { post_room = room(); post_stat = PT(TP_STAT); post_floor = PT(TP_FLOOR); }
static void scn_both_due(void)
{
    fu_scenario_t sc;
    step_t st[] = { DRAIN(0, 0), WAIT(floor_emitted), FN(0, to17), FN(1, make_due), FN(4, post_due) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.run_ms = 3000; fe_reset(); run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(post_floor == pre_floor_c + 1u, "floor frames in the tick: %u (want 1)", post_floor - pre_floor_c);
    CHK(post_stat == snap_stat, "the repeat was emitted in the same tick at free 12 (N-3: its own read, threshold 15): pt_stat %u -> %u", snap_stat, post_stat);
    CHK(post_room == 12u, "room after the tick %u (want 12)", post_room);
}

/* ---- the pending slot (MJ-8.10): a press parked, fed in order on resume; a release parked, the model ends released; the floor never restates the stale word ------------------------- */
static uint32_t snap2_rep, snap2_park, snap2_wr, snap2_seq, snap2_hold, snap2_pend; static int snap2_held, snap2_armed;
static void snap_after_report(void)
{
    usbh_pipe_t *m = mpipe();
    snap2_rep = PT(TP_REP); snap2_park = PT(TP_PARK); snap2_wr = fk_cells()->kbw.wr; snap2_seq = S.kb.pk.seq; snap2_hold = PT(TP_HOLD); snap2_pend = PEND_LEN();
    snap2_held = m ? m->held : -1; snap2_armed = m ? m->armed : -1;
}
static void scn_park_press(void)
{
    fu_scenario_t sc; static const uint8_t press[3] = { 1, 0, 0 }, rel[3] = { 0, 0, 0 };
    step_t st[] = { DRAIN(0, 0), WAIT(floor_emitted), FN(0, to12), REPB(30, 0, 1, press), FN(200, snap_after_report), DRAIN(400, 1), REPB(900, 0, 1, rel) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.run_ms = 6000; fe_reset(); run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(snap2_park == 1u && snap2_pend != 0u, "park %u pending %u after the report at free 12 (want 1, 1)", snap2_park, snap2_pend);
    CHK(snap2_rep == snap_rep, "pt_rep %u -> %u: a parked report must not be fed", snap_rep, snap2_rep);
    CHK(snap2_wr == snap_wr && snap2_seq == snap_seq, "wr %u -> %u, seq %u -> %u: a SEQ value was spent without room (MJ-8.5)", snap_wr, snap2_wr, snap_seq, snap2_seq);
    CHK(snap2_held == 1 && snap2_armed == 0, "pipe held %d armed %d (want 1, 0: the slot occupied is a hold, MJ-8.2)", snap2_held, snap2_armed);
    CHK(snap2_hold == 1u, "pt_hold %u (want 1 episode)", snap2_hold);
    CHK(PT(TP_UNPARK) == 1u && PT(TP_PDROP) == 0u && PEND_LEN() == 0u, "unpark %u pdrop %u pending %u after the resume", PT(TP_UNPARK), PT(TP_PDROP), PEND_LEN());
    CHK(mpipe() != NULL && mpipe()->armed == 1 && mpipe()->held == 0, "the pipe is not armed again after the feed");
    { static char f[32768]; frames(f, sizeof f); CHK(ntok(f, "T01") >= 1, "the parked press never reached the wire (frames: %s)", f); }
    CHK(pm.btn == 0u, "model btn %u at the end (the release report followed the press)", pm.btn);
    CHK(PT(TP_REP) == snap_rep + 2u, "pt_rep %u (want %u: the parked report and the later one, each fed once)", PT(TP_REP), snap_rep + 2u);
    CHK(br.seq_gaps == 0u && PT(TP_LOST) == 0u && PT(TP_DROP) == 0u, "gaps %u lost %u drop %u", br.seq_gaps, PT(TP_LOST), PT(TP_DROP));
}
static int btn_after_resume;
static void rec_btn(void) { btn_after_resume = (int)pm.btn; }
static void scn_park_release(void)      /* FP10's case: a report that RELEASES a held button is parked; the model's button word ends 0 and STAYS 0 while the floor runs */
{
    fu_scenario_t sc; static const uint8_t press[3] = { 1, 0, 0 }, rel[3] = { 0, 0, 0 };
    step_t st[] = { REPB(30, 0, 1, press), DRAIN(100, 0), WAIT(floor_emitted), FN(0, to12), REPB(30, 0, 1, rel), FN(200, snap_after_report), DRAIN(300, 1), FN(900, rec_btn) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.run_ms = 7000; fe_reset(); run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(snap2_pend != 0u && snap2_park == 1u && snap2_held == 1, "the release was not parked: pending %u park %u held %d", snap2_pend, snap2_park, snap2_held);
    CHK(btn_after_resume == 0, "the model's button word is %d after the parked release was fed (want 0)", btn_after_resume);
    CHK(pm.btn == 0u, "model btn %u at the end (the floor restated the stale word?)", pm.btn);
    CHK(PT(TP_UNPARK) == 1u && PEND_LEN() == 0u, "unpark %u pending %u", PT(TP_UNPARK), PEND_LEN());
    CHK(br.seq_gaps == 0u, "gaps %u", br.seq_gaps);
}

/* a mouse report at free 17 (above the report's need of 15) is FED, not parked: the reserve of N-3 is on the TIMED duties only (kills R7: the reserve applied to the report's room test) */
static void scn_mouse_report_at_17(void)
{
    fu_scenario_t sc; static const uint8_t r[3] = { 0, 5, 5 };
    step_t st[] = { DRAIN(0, 0), WAIT(floor_emitted), FN(0, to17), REPB(0, 0, 1, r), FN(100, snap_after_report) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.run_ms = 3000; fe_reset(); run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(snap2_rep == snap_rep + 1u && snap2_park == snap_park, "rep %u -> %u park %u -> %u (want fed, not parked: free 17 >= 15)", snap_rep, snap2_rep, snap_park, snap2_park);
    CHK(snap2_wr == snap_wr + 10u, "wr %u -> %u (want two frames, X01 Y01: 10 bytes)", snap_wr, snap2_wr);
}

/* ---- C-A (Gate 2 attempt 2): core 0 drains between the room test and the arm decision of ONE report: free 12 at the test (parked), 92 at the arm test: the occupied slot alone refuses; the pipe must be HELD ---- */
static void seam_drain(int where) { seam_calls++; if (where == 1 && seam_calls == 1) core0_drain(80u); }
static void arm_seam(void) { usbp_seam = seam_drain; }
static void scn_park_ca(void)
{
    fu_scenario_t sc; static const uint8_t press[3] = { 1, 0, 0 }, rel[3] = { 0, 0, 0 };
    step_t st[] = { DRAIN(0, 0), WAIT(floor_emitted), FN(0, to12), FN(1, arm_seam), REPB(30, 0, 1, press), DRAIN(300, 1), REPB(800, 0, 1, rel) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.run_ms = 6000; fe_reset(); run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(seam_calls >= 1, "usbp_seam was never called: the glue must call usbp_seam(1) between the mouse room test and the arm decision under USBH_HOST_FAKE (INTERFACE_NOTES_B.txt)");
    CHK(PT(TP_PARK) == 1u, "pt_park %u (want 1: free 12 at the room test)", PT(TP_PARK));
    CHK(PT(TP_HOLD) == 1u, "pt_hold %u (want 1: the occupied slot refused the arm test although free read 92, and every refusal is a hold)", PT(TP_HOLD));
    CHK(PT(TP_UNPARK) == 1u && PEND_LEN() == 0u, "the next hold_poll step must feed the slot once: unpark %u pending %u", PT(TP_UNPARK), PEND_LEN());
    CHK(mpipe() != NULL && mpipe()->armed == 1 && mpipe()->held == 0, "the pipe was left neither armed nor held (FP34): armed %d held %d", mpipe() ? mpipe()->armed : -1, mpipe() ? mpipe()->held : -1);
    CHK(PT(TP_REP) >= 2u, "the stream did not go on after the feed: pt_rep %u", PT(TP_REP));
    CHK(pm.btn == 0u, "model btn %u (press then release)", pm.btn);
    CHK(br.seq_gaps == 0u, "gaps %u", br.seq_gaps);
}

/* ---- the pad's room test (5): at free 7 the report is fed (leaves 2), at free 2 it is discarded un-fed, no SEQ spent, the pipe held, restated after the drain (MJ-8.5 (b), MJ-7.7 (d)) ---- */
static uint32_t padsnap_rep, padsnap_lost, padsnap_hold; static uint32_t padsnap_wr, padsnap_seq; static int padsnap_armed, padsnap_held;
static void snap_pad(void)
{
    usbh_pipe_t *p = ppipe();
    padsnap_rep = PT(TD_REP); padsnap_lost = PT(TD_LOST); padsnap_hold = PT(TD_HOLD); padsnap_wr = fk_cells()->kbw.wr; padsnap_seq = S.kb.pk.seq;
    padsnap_armed = p ? p->armed : -1; padsnap_held = p ? p->held : -1;
}
static void scn_pad_room_2(void)
{
    fu_scenario_t sc;
    step_t st[] = { DRAIN(0, 0), FN(0, to2), REPB(40, 0, 1, PL), FN(200, snap_pad), DRAIN(300, 1), REPB(700, 0, 1, PL) };
    base(&sc); add(&sc, DK_PRO, 4, 300); sc.run_ms = 5000; run(&sc, st, NSTEP(st)); wire_checks_x(0);
#ifdef AM_CORES_USB_PAD
    /* AMENDED BY NAME by R0576 (SPEC OP-7.5, OP-13.2; ADR-0093 A2.3 amends MJ-8.5 (b) and MJ-7.7 (d); RATIFIED 2026-11-30; Gate 3, 2026-12-01): under AMINDS_USB_PAD the pad is STATE - the
     * report at free 2 is FED and its word stored, nothing is staged and no SEQ value spent (the next row, unchanged), the dirty flag set; hold_poll flushes W04 before it re-arms the pipe.
     * Without the option this row reads as R0574 wrote it (#else). */
    CHK(padsnap_lost == 0u && padsnap_rep == 1u, "lost %u rep %u at free 2 (want 0, 1 under R0576: fed, the word deferred)", padsnap_lost, padsnap_rep);
#else
    CHK(padsnap_lost == 1u && padsnap_rep == 0u, "lost %u rep %u at free 2 (want 1, 0: discarded un-fed)", padsnap_lost, padsnap_rep);
#endif
    CHK(padsnap_wr == snap_wr && padsnap_seq == snap_seq, "wr or seq moved: no SEQ value may be spent without room");
    CHK(padsnap_held == 1 && padsnap_armed == 0 && padsnap_hold == 1u, "pipe held %d armed %d pd_hold %u (want 1 0 1)", padsnap_held, padsnap_armed, padsnap_hold);
    CHK(ppipe() != NULL && ppipe()->armed == 1 && ppipe()->held == 0, "the pad pipe was not armed again after the drain");
    { static char f[32768]; frames(f, sizeof f); CHK(ntok(f, "W04") == 1, "the restated report must give W04 once: %s", f); }
#ifdef AM_CORES_USB_PAD
    CHK(PT(TD_CHG) == 1u && PT(TD_LOST) == 0u && br.seq_gaps == 0u, "chg %u lost %u gaps %u (R0576: the one W04 is the flush; pd_lost stays 0)", PT(TD_CHG), PT(TD_LOST), br.seq_gaps);   /* AMENDED BY NAME by R0576, as above */
#else
    CHK(PT(TD_CHG) == 1u && PT(TD_LOST) == 1u && br.seq_gaps == 0u, "chg %u lost %u gaps %u", PT(TD_CHG), PT(TD_LOST), br.seq_gaps);
#endif
}
static void scn_pad_room_7(void)
{
    fu_scenario_t sc;
    step_t st[] = { DRAIN(0, 0), FN(0, to7), REPB(40, 0, 1, PL), FN(200, snap_pad), DRAIN(300, 1) };
    base(&sc); add(&sc, DK_PRO, 4, 300); sc.run_ms = 4000; run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(padsnap_rep == 1u && padsnap_lost == 0u, "rep %u lost %u at free 7 (want 1, 0: fed)", padsnap_rep, padsnap_lost);
    CHK(padsnap_wr == snap_wr + 5u, "wr %u -> %u (want one 5-byte W04 frame)", snap_wr, padsnap_wr);
    { static char f[32768]; frames(f, sizeof f); CHK(ntok(f, "W04") == 1, "W04 count: %s", f); }
}

/* ---- Gate 3 mutants run 1 (P05): the arm decision per KIND at the levels between the needs: a pad pipe (need 5) is armed at free 7 by an UNCHANGED report; a mouse pipe (need 15) is HELD at free 12 after a short report ----- */
static uint32_t ak_hold, ak_rep, ak_short;
static void snap_ak(void) { ak_hold = PT(TD_HOLD); ak_rep = PT(TD_REP); }
static void snap_akm(void) { ak_hold = PT(TP_HOLD); ak_rep = PT(TP_REP); ak_short = PT(TP_SHORT); }
static void scn_arm_pad_7(void)
{
    fu_scenario_t sc;
    step_t st[] = { DRAIN(0, 0), FN(0, to7), REPB(40, 0, 1, PN), REPB(80, 0, 1, PN), REPB(120, 0, 1, PN), FN(200, snap_ak), DRAIN(300, 1) };
    base(&sc); add(&sc, DK_PRO, 4, 300); sc.run_ms = 4000; run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(ak_rep == 3u && ak_hold == 0u, "pad at free 7: rep %u hold %u (want 3, 0: need 5, the pipe stays armed)", ak_rep, ak_hold);
}
static void scn_arm_mouse_12(void)
{
    fu_scenario_t sc;
    static const uint8_t r2[2] = { 1, 5 }, r3[3] = { 0, 5, 5 };
    step_t st[] = { DRAIN(0, 0), FN(0, to12), REPB(40, 0, 1, r2), FN(200, snap_akm), DRAIN(300, 1), REPB(700, 0, 1, r3) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.run_ms = 4000; run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(ak_short == 1u && ak_hold == 1u, "mouse at free 12 after a short report: short %u hold %u (want 1, 1: need 15, the pipe is held)", ak_short, ak_hold);
    CHK(PT(TP_REP) == 1u, "pt_rep %u (want 1: the report after the drain is fed, the held pipe re-armed)", PT(TP_REP));
}

/* ---- Gate 3 mutants run 1 (P36, P38): TWO mouse interfaces: a report that completes on the second while the first's report waits in the slot is DISCARDED un-fed and counted (pt_lost, a FAIL in the reader: MJ-8.10 (2));
 * the slot is fed by usbh_ptr_hold_poll only, never from usbh_ptr_report: a report that completes in the very step in which core 0 resumes finds the slot still occupied ----------------------------------- */
static uint32_t tw_lost, tw_park, tw_rep, tw_pend;
static void snap_tw(void) { tw_lost = PT(TP_LOST); tw_park = PT(TP_PARK); tw_rep = PT(TP_REP); tw_pend = PEND_LEN(); }
static void scn_park_two_ifs(void)
{
    fu_scenario_t sc; static const uint8_t press[3] = { 1, 0, 0 }, mv[3] = { 0, 5, 5 };
    step_t st[] = { DRAIN(0, 0), WAIT(floor_emitted), FN(0, to12), REPB(30, 0, 1, press), REPB(50, 0, 2, mv), FN(200, snap_tw), DRAIN(400, 1) };
    base(&sc); add(&sc, DK_MOUSE2, 1, 300); sc.run_ms = 6000; fe_reset(); run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(tw_park == 1u && tw_pend != 0u, "park %u pending %u (want 1, 1: the press waits in the slot)", tw_park, tw_pend);
    CHK(tw_lost == 1u, "pt_lost %u (want 1: the second interface's report found the slot occupied and was discarded un-fed)", tw_lost);
    CHK(PT(TP_UNPARK) == 1u && PEND_LEN() == 0u, "unpark %u pending %u after the resume (the parked press fed once)", PT(TP_UNPARK), PEND_LEN());
    { static char f[32768]; frames(f, sizeof f); CHK(ntok(f, "T01") >= 1, "the parked press never reached the wire (frames: %s)", f); }
}
static void scn_park_resume_same_step(void)
{
    fu_scenario_t sc; static const uint8_t press[3] = { 1, 0, 0 }, mv[3] = { 0, 5, 5 };
    step_t st[] = { DRAIN(0, 0), WAIT(floor_emitted), FN(0, to12), REPB(30, 0, 1, press), FN(200, snap_tw), DRAIN(400, 1), REPB(400, 0, 2, mv) };
    base(&sc); add(&sc, DK_MOUSE2, 1, 300); sc.run_ms = 6000; fe_reset(); run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(tw_park == 1u && tw_pend != 0u, "park %u pending %u (want 1, 1)", tw_park, tw_pend);
    CHK(PT(TP_UNPARK) == 1u && PEND_LEN() == 0u, "unpark %u pending %u at the end", PT(TP_UNPARK), PEND_LEN());
    CHK(PT(TP_LOST) == 1u && PT(TP_REP) == 1u, "lost %u rep %u (want 1, 1: the second interface's report completed in the step in which core 0 resumed, BEFORE hold_poll fed the slot, found it occupied and was discarded; a feed from the report path would give 0, 2)", PT(TP_LOST), PT(TP_REP));
}

/* ---- Gate 3 mutants run 1 (Q47, Q48): the arm decision at the arm sites with core 0 NOT reading (live_ms) and the ring pre-filled BEFORE the device mounts / BEFORE the endpoint reset: the pipe is HELD at the kind's need ---- */
static int ar_filled, ar_sampled; static uint32_t ar_target, ar_fill_ms, ar_hold; static int ar_held, ar_armed; static int ar_pad;
static void ar_monitor(uint64_t ms)
{
    if (!ar_filled && ms >= ar_fill_ms) { ar_filled = 1; prefill_to(ar_target); }
    if (!ar_sampled && ms >= 2800u) {
        usbh_pipe_t *p = ar_pad ? ppipe() : mpipe();
        ar_sampled = 1; ar_held = p ? p->held : -1; ar_armed = p ? p->armed : -1; ar_hold = ar_pad ? PT(TD_HOLD) : PT(TP_HOLD);
    }
}
static void ar_case(int pad, uint32_t target, uint32_t fill_ms, int epreset)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); add(&sc, pad ? DK_PRO : DK_MOUSE, pad ? 4 : 1, 300);
    if (epreset) { sc.int_err_kind = pad ? DK_PRO : DK_MOUSE; sc.int_err_n = 1; sc.int_err_ms = 900; }
    sc.run_ms = 6000; live_ms = 3000u; ready_ms = 3300u; ar_filled = ar_sampled = 0; ar_target = target; ar_fill_ms = fill_ms; ar_pad = pad; per_step = ar_monitor;
    run(&sc, st, 0); wire_checks_x(0); live_ms = 0u;
}
static void scn_arm_e16_mouse(void)
{
    ar_case(0, 12u, 200u, 0);
    CHK(ar_held == 1 && ar_armed == 0 && ar_hold == 1u, "mouse mounted at free 7 (12 less the attach frame): held %d armed %d pt_hold %u (want 1, 0, 1: need 15 at E16)", ar_held, ar_armed, ar_hold);
    CHK(mpipe() != NULL && mpipe()->armed == 1 && mpipe()->held == 0, "the held mouse pipe was not armed after core 0 started reading");
}
static void scn_arm_e16_pad(void)
{
    ar_case(1, 7u, 200u, 0);
    CHK(ar_held == 1 && ar_armed == 0 && ar_hold == 1u, "pad mounted at free 2 (7 less the attach frame): held %d armed %d pd_hold %u (want 1, 0, 1: need 5 at E16)", ar_held, ar_armed, ar_hold);
    CHK(ppipe() != NULL && ppipe()->armed == 1 && ppipe()->held == 0, "the held pad pipe was not armed after core 0 started reading");
}
static void scn_arm_missed_mouse(void)       /* the CC_MISSED re-arm (usb_enum.c): counted only, no halt; the arm decision still applies */
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.int_miss_kind = DK_MOUSE; sc.int_miss_ms = 900;
    sc.run_ms = 6000; live_ms = 3000u; ready_ms = 3300u; ar_filled = ar_sampled = 0; ar_target = 12u; ar_fill_ms = 800u; ar_pad = 0; per_step = ar_monitor;
    run(&sc, st, 0); wire_checks_x(0); live_ms = 0u;
    CHK(ar_held == 1 && ar_armed == 0 && ar_hold == 1u, "mouse after a Missed Service Error at free 12: held %d armed %d pt_hold %u (want 1, 0, 1: need 15 at the re-arm)", ar_held, ar_armed, ar_hold);
    CHK(mpipe() != NULL && mpipe()->armed == 1 && mpipe()->held == 0 && PT(TP_UNMOUNT) == 0u, "the held mouse pipe was not armed after core 0 started reading (or it was unmounted)");
}
static void scn_arm_epreset_mouse(void)
{
    ar_case(0, 12u, 800u, 1);
    CHK(ar_held == 1 && ar_armed == 0 && ar_hold == 1u, "mouse after J_EPRESET at free 12: held %d armed %d pt_hold %u (want 1, 0, 1: need 15 at the re-arm)", ar_held, ar_armed, ar_hold);
    CHK(mpipe() != NULL && mpipe()->armed == 1 && mpipe()->held == 0 && PT(TP_UNMOUNT) == 0u, "the held mouse pipe was not armed after core 0 started reading");
}

/* ---- FP11: an EDGE group that does not fit is dropped whole and counted, the SEQ spent, the bridge sees the gap; the keyboard's unit is NOT reset by a mouse drop (FP13, MJ-8.3) ---------- */
static void scn_edge_drop(void)
{
    fu_scenario_t sc; int i;
    step_t st[] = { DRAIN(0, 0), WAIT(floor_emitted), FN(0, to2), UNPLUG(50, 0), DRAIN(400, 1) };
    base(&sc); i = add(&sc, DK_MOUSE, 1, 300); sc.dev[i].reconnect_ms = 700; sc.run_ms = 7000; fe_reset(); run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(PT(TP_DROP) == 1u, "pt_drop %u (want 1: the unmount group did not fit at free 2)", PT(TP_DROP));
    CHK(PT(TP_UNMOUNT) == 0u, "pt_unmount %u counts a dropped group (the counters count PUBLISHED frames only)", PT(TP_UNMOUNT));
    CHK(br.seq_gaps >= 1u, "seq_gaps %u: the dropped edge must be a gap for the bridge at the next frame", br.seq_gaps);
    CHK(pm.ptr_present, "the replugged mouse is not present in the model");
}
static void scn_drop_keeps_kbd_unit(void)
{
    fu_scenario_t sc; static const uint8_t ka[8] = { 0, 0, 0x04, 0, 0, 0, 0, 0 }, kab[8] = { 0, 0, 0x04, 0x05, 0, 0, 0, 0 };
    step_t st[] = { REPB(30, 0, 1, ka), DRAIN(80, 0), WAIT(floor_emitted), FN(0, to2), UNPLUG(50, 1), DRAIN(300, 1), REPB(500, 0, 1, kab) };
    base(&sc); add(&sc, DK_KBD, 3, 300); add(&sc, DK_MOUSE, 1, 300); sc.run_ms = 6000; fe_reset(); run(&sc, st, NSTEP(st)); wire_checks_x(0);
    { static char f[32768]; frames(f, sizeof f);
      CHK(PT(TP_DROP) == 1u, "pt_drop %u (want 1)", PT(TP_DROP));
      CHK(KB(KB_DROP) == 0u, "kb_drop %u: the mouse's drop was counted as the keyboard's (MJ-8.3)", KB(KB_DROP));
      CHK(ntok(f, "M20") == 1 && ntok(f, "M35") == 1, "a mouse drop reset the keyboard's unit: spurious MAKEs (frames: %s)", f); }
}

/* ---- the slot at an unmount (FP33: no ghost press), at DEAD, and the discard counted (MJ-8.10 (5)) ---------------------------------------------------------------------------------- */
static void scn_park_then_rule1(void)
{
    fu_scenario_t sc; static const uint8_t press[3] = { 1, 0, 0 }; int i;
    step_t st[] = { DRAIN(0, 0), WAIT(floor_emitted), FN(0, to12), REPB(30, 0, 1, press), DRAIN(3200, 1) };
    base(&sc); i = add(&sc, DK_MOUSE, 1, 300); sc.dev[i].fold_at_ms = 2500; sc.dev[i].fold_ms = 50; sc.run_ms = 8000; fe_reset(); run(&sc, st, NSTEP(st)); wire_checks_x(0);
    { static char f[32768]; frames(f, sizeof f);
      CHK(ntok(f, "T01") == 0, "a parked press was fed after the unmount: a ghost press (frames: %s)", f);
      CHK(ntok(f, "D00") == 1 && ntok(f, "D01") >= 2, "D00 %d D01 %d (rule 1: a detach then an attach)", ntok(f, "D00"), ntok(f, "D01")); }
    CHK(PT(TP_PARK) == 1u && PT(TP_PDROP) == 1u && PT(TP_UNPARK) == 0u && PEND_LEN() == 0u, "park %u pdrop %u unpark %u pending %u (want 1 1 0 0)", PT(TP_PARK), PT(TP_PDROP), PT(TP_UNPARK), PEND_LEN());
    CHK(pm.btn == 0u, "model btn %u (the press never reached it)", pm.btn);
    CHK(PT(TP_DROP) == 0u, "pt_drop %u", PT(TP_DROP));
}
static void arm_guard(void) { S.guard = 1u; }
static void scn_park_then_dead(void)
{
    fu_scenario_t sc; static const uint8_t press[3] = { 1, 0, 0 };
    step_t st[] = { DRAIN(0, 0), WAIT(floor_emitted), FN(0, to12), REPB(30, 0, 1, press), FN(300, arm_guard), DRAIN(600, 1) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.run_ms = 5000; fe_reset(); run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(S.phase == USB_ST_DEAD && S.dead_why == USBH_WHY_GUARD, "phase %u why %u", S.phase, S.dead_why);
    { static char f[32768]; frames(f, sizeof f); CHK(ntok(f, "T01") == 0 && ntok(f, "D00") == 1, "frames after DEAD with a parked press: %s", f); }
    CHK(PT(TP_PDROP) == 1u && PEND_LEN() == 0u, "pdrop %u pending %u", PT(TP_PDROP), PEND_LEN());
}

/* ---- DEAD (MJ-8.8): the keyboard's unmount first, then the mouse's and the pad's, all BEFORE the one DEAD snapshot (IP1 holds in it); the guest's state is cleared ------------------------- */
static void scn_dead_three(void)
{
    fu_scenario_t sc; usb_cells_t *c = fk_cells(); static const uint8_t ka[8] = { 0, 0, 0x04, 0, 0, 0, 0, 0 }, press[3] = { 1, 0, 0 };
    step_t st[] = { REPB(40, 0, 1, ka), REPB(50, 1, 1, press), REPB(60, 2, 1, PL), FN(300, arm_guard) };
    uint32_t sum;
    base(&sc); add(&sc, DK_KBD, 3, 300); add(&sc, DK_MOUSE, 1, 300); add(&sc, DK_PRO, 4, 300); sc.run_ms = 6000; run(&sc, st, NSTEP(st)); wire_checks();
    CHK(S.phase == USB_ST_DEAD && S.dead_why == USBH_WHY_GUARD, "phase %u why %u", S.phase, S.dead_why);
    { static char f[32768]; const char *s0, *d0, *d2; core_frames(f, sizeof f);
      s0 = strstr(f, "S0"); d0 = strstr(f, "D00"); d2 = strstr(f, "D02");
      CHK(s0 != NULL && d0 != NULL && d2 != NULL, "unmount frames missing: %s", f);
      CHK(s0 != NULL && d0 != NULL && d2 != NULL && s0 < d0 && s0 < d2, "order: usbh_kbd_dead (S0) must come BEFORE usbh_ptr_dead's frames (MJ-8.8): %s", f); }
    CHK(c->stat.state == USB_ST_DEAD, "the published state is not DEAD");
    sum = c->stat.kb[KB_FR] + c->stat.pt[TP_FR] + c->stat.pt[TP_FLOOR] + c->stat.pt[TP_STAT] + c->stat.pt[TP_MOUNT] + c->stat.pt[TP_UNMOUNT] + c->stat.pt[TD_CHG] + c->stat.pt[TD_MOUNT] + c->stat.pt[TD_UNMOUNT] + c->stat.pt[TD_UNSUP];
    CHK(c->stat.kb[KB_WR] == 5u * sum && c->stat.kb[KB_WR] == c->kbw.wr, "DEAD snapshot: kb_wr %u, 5 * frames %u, wr %u (IP1; a call after the publication leaves it behind)", c->stat.kb[KB_WR], 5u * sum, c->kbw.wr);
    CHK(c->stat.pt[TP_UNMOUNT] == 1u && c->stat.pt[TD_UNMOUNT] == 1u && c->stat.kb[KB_UNMOUNT] == 1u, "snapshot unmounts: mouse %u pad %u kbd %u", c->stat.pt[TP_UNMOUNT], c->stat.pt[TD_UNMOUNT], c->stat.kb[KB_UNMOUNT]);
    CHK(pm.btn == 0u && pm.sw == 0u && !pm.ptr_present && !pm.sw_present && !br.present, "the guest was not cleared: btn %u sw %u ptr %d sw %d kbd %d", pm.btn, pm.sw, (int)pm.ptr_present, (int)pm.sw_present, (int)br.present);
    CHK(count("[USBH] dead") == 1 && has("why=guard"), "DEAD logged %d times", count("[USBH] dead"));
    CHK(mpipe() == NULL && ppipe() == NULL && kpipe() == NULL, "pk or kbd flags left set after DEAD");
}

/* ---- the stage guard (MJ-8.4): an overrun in the shared stage seen by a mouse or pad entry point: note ptstage, DEAD why ptr, the stage reset WITHOUT the keyboard's unit ---------------------- */
static void poke_stage(void) { S.kb.stage_n = 126u; }
static void scn_stage_guard_mouse(void)
{
    fu_scenario_t sc; static const uint8_t r[3] = { 0, 5, 5 };
    step_t st[] = { FN(0, poke_stage), REPB(0, 0, 1, r) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.run_ms = 4000; run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(S.phase == USB_ST_DEAD && S.dead_why == USBH_WHY_PTR, "phase %u why %u (want DEAD, ptr)", S.phase, S.dead_why);
    CHK(has("what=ptstage n=128") && has("why=ptr"), "no ptstage note n=128 or no why=ptr");
    CHK(!has("kbstage"), "the keyboard's overrun note for a mouse overrun");
    CHK(S.kb.stage_n == 0u && S.kb.stage_fr == 0u && S.kb.stage_over == 0u, "the stage was not reset");
    CHK(count("[USBH] dead") == 1, "DEAD logged %d times", count("[USBH] dead"));
}
static void scn_stage_guard_pad(void)
{
    fu_scenario_t sc;
    step_t st[] = { FN(0, poke_stage), REPB(0, 0, 1, PL) };
    base(&sc); add(&sc, DK_PRO, 4, 300); sc.run_ms = 4000; run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(S.phase == USB_ST_DEAD && S.dead_why == USBH_WHY_PTR && has("what=ptstage n=128"), "phase %u why %u", S.phase, S.dead_why);
}
static void poke_stage_due(void) { S.kb.stage_n = 126u; PTS_SET_DUE(); }
static void scn_tick_stops_after_dead(void)     /* N11: the tick's guard declares DEAD after the FLOOR's group: the repeat is NOT staged or published afterwards */
{
    fu_scenario_t sc;
    step_t st[] = { DRAIN(0, 1), FN(200, poke_stage_due) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.run_ms = 4000; run(&sc, st, NSTEP(st)); wire_checks_x(0);
    CHK(S.phase == USB_ST_DEAD && S.dead_why == USBH_WHY_PTR, "phase %u why %u", S.phase, S.dead_why);
    CHK(PT(TP_STAT) == 0u, "pt_stat %u: the tick went on to the repeat after usbh_dead (N-1, N11)", PT(TP_STAT));
    CHK(count("[USBH] dead") == 1 && count("what=ptstage") == 1, "dead %d ptstage notes %d", count("[USBH] dead"), count("what=ptstage"));
}

/* ---- the shared publisher and the two helpers, called directly on the live state after a run (MJ-8.3 (1)-(3)) ---------------------------------------------------------------------- */
static void scn_publisher_direct(void)
{
    fu_scenario_t sc; usb_cells_t *c = fk_cells(); static const uint8_t ka[8] = { 0, 0, 0x04, 0, 0, 0, 0, 0 };
    step_t st[] = { REPB(40, 0, 1, ka) };
    usbh_pub_t p; am_hid_report_t rep_before; uint32_t wr0, fr0, drop0, i;
    base(&sc); add(&sc, DK_KBD, 3, 300); sc.run_ms = 3000; run(&sc, st, NSTEP(st)); wire_checks();
    CHK(S.phase != USB_ST_DEAD, "DEAD before the direct calls");
    finish_drain();
    CHK(usbh_kbd_free() == room(), "usbh_kbd_free %u != the ring's room %u", usbh_kbd_free(), room());
    p = usbh_kbd_publish();
    CHK(p.published == 0u && p.dropped == 0u, "an empty stage: published %u dropped %u (want 0 0)", p.published, p.dropped);
    wr0 = c->kbw.wr; fr0 = KB(KB_FR); drop0 = KB(KB_DROP); rep_before = S.kb.rep;
    for (i = 0u; i < 2u; i++) { uint8_t f[AM_PKT_LEN]; am_pkt_encode(f, S.kb.pk.seq, AM_PKT_PTR_DX, 0u); S.kb.pk.seq = (uint8_t)(S.kb.pk.seq + 1u); memcpy(S.kb.stage + 5u * i, f, 5u); }
    S.kb.stage_n = 10u; S.kb.stage_fr = 2u;
    p = usbh_kbd_publish();
    CHK(p.published == 2u && p.dropped == 0u && c->kbw.wr == wr0 + 10u && KB(KB_WR) == wr0 + 10u, "published %u dropped %u wr %u (want 2 0 %u)", p.published, p.dropped, c->kbw.wr, wr0 + 10u);
    CHK(KB(KB_FR) == fr0 && KB(KB_DROP) == drop0, "the publisher touched kb_fr or kb_drop (it must not: MJ-8.3 (1)): %u %u", KB(KB_FR), KB(KB_DROP));
    CHK(S.kb.stage_n == 0u && S.kb.stage_fr == 0u, "stage not emptied");
    finish_drain();
    prefill_to(2u);
    S.kb.stage_n = 10u; S.kb.stage_fr = 2u;
    wr0 = c->kbw.wr;
    p = usbh_kbd_publish();
    CHK(p.published == 0u && p.dropped == 2u && c->kbw.wr == wr0, "no room: published %u dropped %u (want 0 2), wr moved %u", p.published, p.dropped, c->kbw.wr - wr0);
    CHK(memcmp(&rep_before, &S.kb.rep, sizeof rep_before) == 0, "the publisher reset the keyboard's unit on a drop (MJ-8.3 (1): the keyboard's entry points do that)");
    CHK(S.kb.stage_n == 0u && S.kb.stage_fr == 0u, "stage not emptied after a drop");
    /* the guard helper: resets the stage WITHOUT the unit, returns the stage_n reached, 0 otherwise */
    S.kb.stage_over = 0u; S.kb.stage_n = 3u;
    CHK(usbh_kbd_stage_guard() == 0u && S.kb.stage_n == 3u, "the guard acted without an overrun");
    S.kb.stage_over = 1u; S.kb.stage_n = 128u; S.kb.stage_fr = 25u;
    CHK(usbh_kbd_stage_guard() == 128u, "the guard did not return the stage_n reached");
    CHK(S.kb.stage_n == 0u && S.kb.stage_fr == 0u && S.kb.stage_over == 0u, "the guard did not reset the stage");
    CHK(memcmp(&rep_before, &S.kb.rep, sizeof rep_before) == 0, "usbh_kbd_stage_guard reset the keyboard's unit (NEW-3 through another door)");
}

/* ---- the three tenants together: ONE SEQ stream, every mount order, the frames of the families interleave whole (T-CELLS-P; FP12) ----------------------------------------------------------- */
static void picked(const char *f, const char *kinds, char *out, size_t cap)
{
    char tmp[4096]; char *tkn; size_t k = 0u;
    strncpy(tmp, f, sizeof tmp - 1u); tmp[sizeof tmp - 1u] = '\0'; out[0] = '\0';
    for (tkn = strtok(tmp, " "); tkn != NULL; tkn = strtok(NULL, " ")) {
        if (strchr(kinds, tkn[0]) != NULL && k + strlen(tkn) + 2u < cap) { if (k) out[k++] = ' '; memcpy(out + k, tkn, strlen(tkn) + 1u); k += strlen(tkn); }
    }
}
static void three_case(int tk, int tm, int tp)
{
    fu_scenario_t sc; static const uint8_t ka[8] = { 0, 0, 0x04, 0, 0, 0, 0, 0 }, ku[8] = { 0 }, mv[3] = { 0, 5, 5 };
    step_t st[] = { REPB(40, 0, 1, ka), REPB(80, 0, 1, ku), REPB(120, 1, 1, mv), REPB(160, 2, 1, PL), REPB(200, 2, 1, PN) };
    char got[512];
    base(&sc); add(&sc, DK_KBD, 3, tk); add(&sc, DK_MOUSE, 1, tm); add(&sc, DK_PRO, 4, tp); sc.run_ms = 5000; run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    { static char f[32768]; core_frames(f, sizeof f); picked(f, "MBXYW", got, sizeof got);
      CHK(strcmp(got, "M20 B20 X01 Y01 W04 W00") == 0, "the events of the three families, in order: %s", got);
      CHK(ntok(f, "S1") == 1 && ntok(f, "D01") == 1 && ntok(f, "D03") == 1, "attach frames S1 %d D01 %d D03 %d (want 1 each)", ntok(f, "S1"), ntok(f, "D01"), ntok(f, "D03")); }
    CHK(br.present && pm.ptr_present && pm.sw_present, "present: kbd %d ptr %d sw %d", (int)br.present, (int)pm.ptr_present, (int)pm.sw_present);
    CHK(PT(TP_MOUNT) == 1 && PT(TD_MOUNT) == 1 && KB(KB_MOUNT) == 1, "mounts %u %u %u", PT(TP_MOUNT), PT(TD_MOUNT), KB(KB_MOUNT));
    CHK(fk_cells()->kbw.wr % 5u == 0u, "wr %u is not a multiple of 5 (a torn group)", fk_cells()->kbw.wr);
}
static void scn_three_kmp(void) { three_case(300, 600, 900); }
static void scn_three_mpk(void) { three_case(900, 300, 600); }
static void scn_three_pkm(void) { three_case(600, 900, 300); }
static void scn_second_pad(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); add(&sc, DK_PRO, 4, 300); add(&sc, DK_PRO, 3, 900); sc.run_ms = 4000; ready_ms = 3500u; run(&sc, st, 0); wire_checks();
    { static char f[4096]; frames(f, sizeof f); CHK(ntok(f, "D03") == 1 && ntok(f, "D06") == 0, "two pads: frames %s (want one attach, no refusal: R-USB-PTR-MULTI)", f); }
    CHK(PT(TD_MOUNT) == 1 && PT(TD_UNSUP) == 0, "pd_mount %u unsup %u", PT(TD_MOUNT), PT(TD_UNSUP));
}

/* ---- endpoint errors: one is recovered (J_EPRESET re-arm, the stream goes on); too many disarm the pipe and unmount it, the device kept (MJ-6.9) --------------------------------------- */
static void scn_mouse_eperr(void)
{
    fu_scenario_t sc; static const uint8_t r[3] = { 0, 5, 5 };
    step_t st[] = { REPB(1500, 0, 1, r) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.int_err_kind = DK_MOUSE; sc.int_err_n = 1; sc.int_err_ms = 900; sc.run_ms = 5000; run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    check_core("D01 T00 X01 Y01");
    CHK(mpipe() != NULL && mpipe()->armed == 1 && PT(TP_UNMOUNT) == 0u, "the pipe was not re-armed after the endpoint reset (J_EPRESET)");
}
static void scn_mouse_disarm(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.int_err_kind = DK_MOUSE; sc.int_err_n = 12; sc.int_err_ms = 900; sc.run_ms = 6000; ready_ms = 5500u; run(&sc, st, 0); wire_checks(); clean_wire();
    CHK(dslot() != NULL && dslot()->p[0].disarmed == 1, "the pipe was not disarmed");
    CHK(PT(TP_MOUNT) == 1 && PT(TP_UNMOUNT) == 1 && mpipe() == NULL, "the disarm did not unmount the mouse: %u/%u", PT(TP_MOUNT), PT(TP_UNMOUNT));
    CHK(!pm.ptr_present, "the model still has the mouse attached");
    { static char f[2048]; core_frames(f, sizeof f); CHK(ntok(f, "D00") == 1, "frames %s", f); }
    CHK(dslot() != NULL && dslot()->used, "the device was removed (only the pipe is disarmed)");
}
static void scn_pad_disarm(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); add(&sc, DK_PRO, 4, 300); sc.int_err_kind = DK_PRO; sc.int_err_n = 12; sc.int_err_ms = 900; sc.run_ms = 6000; ready_ms = 5500u; run(&sc, st, 0); wire_checks(); clean_wire();
    check_core("D03 D02");
    CHK(PT(TD_MOUNT) == 1 && PT(TD_UNMOUNT) == 1 && ppipe() == NULL, "pad mount/unmount %u/%u", PT(TD_MOUNT), PT(TD_UNMOUNT));
    CHK(!pm.sw_present, "the model still has the switch device attached");
}
static void scn_rule1_fold(void)
{
    fu_scenario_t sc; int i; step_t st[1] = { { 0 } };
    base(&sc); i = add(&sc, DK_MOUSE, 1, 300); sc.dev[i].fold_at_ms = 2000; sc.dev[i].fold_ms = 50; i = add(&sc, DK_PRO, 4, 300); sc.dev[i].fold_at_ms = 2000; sc.dev[i].fold_ms = 50;
    sc.run_ms = 6000; ready_ms = 5500u; run(&sc, st, 0); wire_checks(); clean_wire();
    { static char f[4096]; core_frames(f, sizeof f);
      CHK(ntok(f, "D01") >= 2 && ntok(f, "D00") == 1 && ntok(f, "D03") >= 2 && ntok(f, "D02") == 1, "rule 1 (detach, then attach): %s", f); }
    CHK(PT(TP_MOUNT) == 2 && PT(TP_UNMOUNT) == 1 && PT(TD_MOUNT) == 2 && PT(TD_UNMOUNT) == 1, "mounts mouse %u/%u pad %u/%u", PT(TP_MOUNT), PT(TP_UNMOUNT), PT(TD_MOUNT), PT(TD_UNMOUNT));
}

/* ======================================== T-PTR-PRE: core 0 reads nothing until kbd_input_init (scripted at 3,000 ms); N-3, scenarios A-G ================================================== */
static uint32_t pre_room_a; static uint32_t pre_defer_a; static char pre_ring[4096]; static int pre_sampled, pre_ringed;
static uint64_t pre_samp_ms;
static void pre_monitor(uint64_t ms)
{
    if (!pre_sampled && ms >= pre_samp_ms) { pre_sampled = 1; pre_room_a = room(); pre_defer_a = PT(TP_DEFER); }
    if (!pre_ringed && ms >= 2900u) { pre_ringed = 1; ring_frames(0u, pre_ring, sizeof pre_ring); }
}
static void pre_after_live(const char *what, int stalled_mouse_first)
{
    usbh_pipe_t *kp = kpipe(), *pp = ppipe(), *mp = mpipe();
    (void)what;
    CHK(!stalled_mouse_first || pre_room_a == 12u, "the ring's room at the stall %u (want 12: N-3's reserve; with threshold 5 it is 2)", pre_room_a);
    CHK(!stalled_mouse_first || pre_defer_a > 0u, "pt_defer %u: the floor never deferred before core 0 started reading", pre_defer_a);
    CHK(ntok(pre_ring, "S1") == 1, "the keyboard's attach frame is not in the ring before init (frames: %s)", pre_ring);
    CHK(ntok(pre_ring, "D03") == 1, "the pad's attach frame is not in the ring before init (frames: %s)", pre_ring);
    CHK(ntok(pre_ring, "D01") >= 1, "the mouse's attach frame is not in the ring before init");
    CHK(KB(KB_DROP) == 0u && PT(TD_DROP) == 0u && PT(TP_DROP) == 0u, "drops: kb %u pad %u mouse %u (want 0 0 0: both attach frames enter at any time)", KB(KB_DROP), PT(TD_DROP), PT(TP_DROP));
    CHK(br.seq_gaps == 0u, "seq_gaps %u after the first drain", br.seq_gaps);
    CHK(br.present && pm.ptr_present && pm.sw_present, "after kbd_input_init: kbd present %d mouse %d pad %d", (int)br.present, (int)pm.ptr_present, (int)pm.sw_present);
    CHK(kp != NULL && kp->armed == 1 && kp->held == 0, "the keyboard pipe is not armed after the drain");
    CHK(pp != NULL && pp->armed == 1 && pp->held == 0, "the pad pipe is not armed after the drain");
    CHK(mp != NULL && mp->armed == 1 && mp->held == 0, "the mouse pipe is not armed after the drain");
    CHK(wire_n == fk_cells()->kbw.wr, "core 0 drained %zu bytes of %u: it started at rd 0 and read the whole ring", wire_n, fk_cells()->kbw.wr);
}
static void pre_case(int tk, int tm, int tp, int stalled_mouse_first, uint64_t samp)
{
    fu_scenario_t sc; static const uint8_t ka[8] = { 0, 0, 0x04, 0, 0, 0, 0, 0 };
    step_t st[] = { REPB(0, 0, 1, ka), REPB(0, 2, 1, PL) };
    static char f[32768];
    base(&sc); add(&sc, DK_KBD, 3, tk); add(&sc, DK_MOUSE, 1, tm); add(&sc, DK_PRO, 4, tp);
    sc.run_ms = 6000; live_ms = 3000u; ready_ms = 3300u; pre_sampled = pre_ringed = 0; pre_samp_ms = samp; pre_ring[0] = '\0'; per_step = pre_monitor;
    run(&sc, st, NSTEP(st)); wire_checks();
    pre_after_live("", stalled_mouse_first);
    core_frames(f, sizeof f);
    CHK(ntok(f, "M20") == 1 && ntok(f, "W04") == 1, "after init the typed key and the stick arrive: %s", f);
    CHK(pm.sw == 4u, "model sw %u", pm.sw);
    CHK(KB(KB_REP) == 1u && PT(TD_CHG) == 1u, "kb_rep %u pd_chg %u", KB(KB_REP), PT(TD_CHG));
    live_ms = 0u;
}
static void scn_pre_a(void) { pre_case(1700, 300, 1900, 1, 1600u); }     /* S2b's order: mouse, keyboard, pad; both attach frames after the stall */
static void scn_pre_b(void) { pre_case(700, 1500, 300, 0, 2800u); }      /* pad, keyboard, mouse: the floor starts last */
static void scn_pre_c(void) { pre_case(300, 1500, 700, 0, 2800u); }      /* keyboard, pad, mouse */
static void scn_pre_d(void) { pre_case(1900, 300, 1700, 1, 1600u); }     /* mouse, pad, keyboard: both attach frames after the stall */

/* E: the documented limit (N-3 "NOT covered"): a THIRD edge group after the stall (the mouse unplugged) is dropped and counted, and the bridge sees the gap */
static void scn_pre_e(void)
{
    fu_scenario_t sc; step_t st[] = { UNPLUG(0, 1) };
    base(&sc); add(&sc, DK_KBD, 3, 1700); add(&sc, DK_MOUSE, 1, 300); add(&sc, DK_PRO, 4, 1900);
    sc.run_ms = 6000; live_ms = 3000u; ready_ms = 2400u; run(&sc, st, NSTEP(st)); wire_checks();
    CHK(KB(KB_DROP) == 0u && PT(TD_DROP) == 0u, "the two attach frames of the reserve were dropped: kb %u pad %u", KB(KB_DROP), PT(TD_DROP));
    CHK(PT(TP_DROP) == 1u, "pt_drop %u (want 1: the third group, the mouse's unmount, found free 2)", PT(TP_DROP));
    CHK(br.present && pm.sw_present, "kbd %d pad %d", (int)br.present, (int)pm.sw_present);
    live_ms = 0u;
}
/* F: the pad first with a held direction (a SW_STATE group takes 5 bytes of the reserve), then the keyboard: the keyboard's attach finds free 2 and is dropped; the pad works */
static int fq_done;
static void inject_pad_early(uint64_t ms) { if (!fq_done && ms >= 1500u) { fq_done = 1; fk_report(2, 1, PL, 9); } }
static void scn_pre_f(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); add(&sc, DK_KBD, 3, 2100); add(&sc, DK_MOUSE, 1, 300); add(&sc, DK_PRO, 4, 1700);
    sc.run_ms = 6000; live_ms = 3000u; ready_ms = 3300u; fq_done = 0; per_step = inject_pad_early; run(&sc, st, 0); wire_checks_x(1);
    CHK(KB(KB_DROP) == 1u, "kb_drop %u (want 1: the keyboard's attach after the pad's attach and its first SW_STATE)", KB(KB_DROP));
    CHK(PT(TD_DROP) == 0u && PT(TD_CHG) == 1u && PT(TD_MOUNT) == 1u, "pad: drop %u chg %u mount %u", PT(TD_DROP), PT(TD_CHG), PT(TD_MOUNT));
    CHK(!br.present, "the keyboard looks present although its attach was dropped");
    CHK(pm.sw_present, "the pad is not attached in the model");
    CHK(br.seq_gaps >= 1u, "seq_gaps %u: the dropped attach is a gap for the bridge at the next frame, which also clears the switch word (am_input_bridge.c clear_pointing)", br.seq_gaps);
    live_ms = 0u;
}
/* G: at the stall (free 12) a mouse report is PARKED (needs 15) and a pad report is FED (needs 5): the reserve is consumed by the pad */
static void scn_pre_g(void)
{
    fu_scenario_t sc; static const uint8_t press[3] = { 1, 0, 0 };
    step_t st[] = { REPB(0, 1, 1, press), REPB(0, 2, 1, PL), FN(150, snap_after_report) };
    base(&sc); add(&sc, DK_KBD, 3, 300); add(&sc, DK_MOUSE, 1, 300); add(&sc, DK_PRO, 4, 300);
    sc.run_ms = 6000; live_ms = 3000u; ready_ms = 2000u; run(&sc, st, NSTEP(st)); wire_checks();
    CHK(snap2_park == 1u && snap2_pend != 0u, "the mouse report at free 12: park %u pending %u (want 1 1)", snap2_park, snap2_pend);
    CHK(PT(TD_REP) == 1u && PT(TD_CHG) == 1u, "the pad report at free 12 was not fed: rep %u chg %u", PT(TD_REP), PT(TD_CHG));
    CHK(PT(TP_UNPARK) == 1u && pm.btn == 1u && pm.sw == 4u, "after init: unpark %u btn %u sw %u", PT(TP_UNPARK), pm.btn, pm.sw);
    CHK(KB(KB_DROP) == 0u && PT(TD_DROP) == 0u && PT(TP_DROP) == 0u, "drops %u %u %u", KB(KB_DROP), PT(TD_DROP), PT(TP_DROP));
    live_ms = 0u;
}

#ifdef USBP_TAGS
/* ---- K8's table, pinned (MJ-5.7): the unit's three indirect sites and the floor's one reach only the ONE callback the glue stored at init; the units here are TAGGING FAKES that record it --------- */
static am_mouse_out_fn tag_out[64]; static void *tag_ctx[64]; static int tag_n;
void am_mouse_report_init(am_mouse_report_t *r) { memset(r, 0, sizeof *r); r->cpi = AM_MOUSE_DEFAULT_CPI; }
void am_mouse_report_feed(am_mouse_report_t *r, const uint8_t *report, uint16_t len, am_mouse_out_fn out, void *ctx)
{
    (void)r;
    if (len < 3u) return;
    if (tag_n < 62) { tag_out[tag_n] = out; tag_ctx[tag_n++] = ctx; tag_out[tag_n] = out; tag_ctx[tag_n++] = ctx; tag_out[tag_n] = out; tag_ctx[tag_n++] = ctx; }
    out(ctx, AM_PKT_PTR_BTN, (uint8_t)(report[0] & 7u)); out(ctx, AM_PKT_PTR_DX, report[1]); out(ctx, AM_PKT_PTR_DY, report[2]);
}
void am_mouse_report_floor(am_mouse_report_t *r, am_mouse_out_fn out, void *ctx)
{
    if (tag_n < 63) { tag_out[tag_n] = out; tag_ctx[tag_n++] = ctx; }
    out(ctx, AM_PKT_PTR_BTN, (uint8_t)r->buttons);
}
static void scn_tags(void)
{
    fu_scenario_t sc; static const uint8_t r[3] = { 1, 5, 5 }; int i;
    step_t st[] = { REPB(40, 0, 1, r), REPB(80, 0, 1, r) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.run_ms = 3000; tag_n = 0; run(&sc, st, NSTEP(st));
    CHK(tag_n >= 8, "calls recorded %d (feed twice = 6, floor >= 2)", tag_n);
    for (i = 1; i < tag_n; i++) { CHK(tag_out[i] == tag_out[0] && tag_out[i] != NULL, "call %d reached a different callback than call 0", i); CHK(tag_ctx[i] == tag_ctx[0], "call %d got another ctx", i); }
    check_core("D01 T00 T01 X05 Y05 T00 T01 X05 Y05 T00");   /* the tagging fake feeds BTN = report[0] & 7, DX, DY of each of the TWO reports (1, 5, 5) and its floor states buttons 0: floor, report, floor, report, floor (collapsed) */
}
#endif

static const scn_t SCNB[] = {
#ifndef USBP_TAGS
    { "floor_level_22", "N-3: free 22 -> 17 -> 12 stall (R3, R1, R2, R5)", scn_floor_level_22 }, { "floor_level_17", "N-3: free 17 -> 12", scn_floor_level_17 },
    { "floor_level_12", "N-3: stalled, floor and repeat deferred (R4, R5)", scn_floor_level_12 }, { "floor_level_7", "N-3", scn_floor_level_7 }, { "floor_level_2", "N-3", scn_floor_level_2 },
    { "stall_resume", "FP10 resume, MJ-8.5", scn_stall_resume },
    { "both_due", "N-3 (1): each room test reads free for itself (R6)", scn_both_due },
    { "park_press", "MJ-8.10, FP10, FP34", scn_park_press }, { "park_release", "MJ-8.10, FP10 (the release case)", scn_park_release }, { "park_ca", "MJ-8.2 C-A, FP34 (the seam)", scn_park_ca }, { "mouse_report_at_17", "N-3: the reserve is for the timed duties only (R7)", scn_mouse_report_at_17 },
    { "pad_room_2", "MJ-8.5 (b), FP10", scn_pad_room_2 }, { "pad_room_7", "MJ-8.5 (b)", scn_pad_room_7 },
    { "park_two_ifs", "MJ-8.10 (2), R-USB-PTR-MULTI (pt_lost)", scn_park_two_ifs }, { "park_resume_same_step", "MJ-8.10 (3) (fed by hold_poll only)", scn_park_resume_same_step },
    { "arm_e16_mouse", "MJ-8.2 (E16)", scn_arm_e16_mouse }, { "arm_e16_pad", "MJ-8.2 (E16)", scn_arm_e16_pad }, { "arm_epreset_mouse", "MJ-8.2 (J_EPRESET re-arm)", scn_arm_epreset_mouse }, { "arm_missed_mouse", "MJ-8.2 (CC_MISSED re-arm)", scn_arm_missed_mouse },
    { "arm_pad_7", "MJ-8.2 (the arm test per kind)", scn_arm_pad_7 }, { "arm_mouse_12", "MJ-8.2 (the arm test per kind)", scn_arm_mouse_12 },
    { "edge_drop", "FP11, R-USB-PTR-DROP", scn_edge_drop }, { "drop_keeps_kbd_unit", "FP13, MJ-8.3", scn_drop_keeps_kbd_unit },
    { "park_then_rule1", "FP33 (rule 1 unmount: no ghost press)", scn_park_then_rule1 }, { "park_then_dead", "MJ-8.8, MJ-8.10 (5)", scn_park_then_dead },
    { "dead_three", "MJ-8.8 (order, one DEAD snapshot, IP1)", scn_dead_three },
    { "stage_guard_mouse", "MJ-8.4", scn_stage_guard_mouse }, { "stage_guard_pad", "MJ-8.4", scn_stage_guard_pad }, { "tick_stops_after_dead", "MJ-8.4, N11", scn_tick_stops_after_dead },
    { "publisher_direct", "MJ-8.3 (1)-(3)", scn_publisher_direct },
    { "three_kmp", "T-CELLS-P, FP12 (order keyboard, mouse, pad)", scn_three_kmp }, { "three_mpk", "T-CELLS-P (mouse, pad, keyboard)", scn_three_mpk }, { "three_pkm", "T-CELLS-P (pad, keyboard, mouse)", scn_three_pkm },
    { "second_pad", "R-USB-PTR-MULTI, MJ-7.6", scn_second_pad },
    { "mouse_eperr", "MJ-6.9 (J_EPRESET re-arm)", scn_mouse_eperr }, { "mouse_disarm", "MJ-6.9 (USBH_ACT_DISARM)", scn_mouse_disarm }, { "pad_disarm", "MJ-7.10", scn_pad_disarm },
    { "rule1_fold", "MJ-6.9 (rule 1: unmount, then enumeration, then mount)", scn_rule1_fold },
    { "pre_a", "T-PTR-PRE A: S2b order mouse, keyboard, pad", scn_pre_a }, { "pre_b", "T-PTR-PRE: pad, keyboard, mouse", scn_pre_b }, { "pre_c", "T-PTR-PRE: keyboard, pad, mouse", scn_pre_c },
    { "pre_d", "T-PTR-PRE: mouse, pad, keyboard", scn_pre_d }, { "pre_e", "T-PTR-PRE E: the documented limit, a third edge group", scn_pre_e },
    { "pre_f", "T-PTR-PRE F: pad then keyboard with a held direction", scn_pre_f }, { "pre_g", "T-PTR-PRE G: mouse report parked, pad report fed at free 12", scn_pre_g },
#else
    { "tags", "MJ-5.7 K8 (the callback is one)", scn_tags },
#endif
    { NULL, NULL, NULL }
};
/* the table main() walks: part A then part B (the tags build has part B's tags scenario only) */
static scn_t SCN[96];
static void build_scn(void)
{
    int i, n = 0;
#ifndef USBP_TAGS
    for (i = 0; SCNA[i].name != NULL; i++) SCN[n++] = SCNA[i];
#endif
    for (i = 0; SCNB[i].name != NULL; i++) SCN[n++] = SCNB[i];
    SCN[n].name = NULL;
}
