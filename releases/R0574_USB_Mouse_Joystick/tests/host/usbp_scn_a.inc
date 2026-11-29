/*
 * usbp_scn_a.inc - R0574 Gate 3, T-PTR scenarios, part A: the mouse path (MJ-6), the joystick path (MJ-7), the named device and the ptt cell (MJ-4, MJ-7.2), the other class 3/0/0
 * interfaces and the descriptor dump (MJ-7.12, MJ-9). Included by test_usbp_glue.c. Each scenario states the rows it covers (MJ-n.m, FPn).
 * The leading T00 in the collapsed mouse frames is the FLOOR's first PTR_BTN (every script waits >= 30 ms after ready, more than the 8 ms of MJ-6.5): it sets have_previous, so the
 * first report does not repeat the button word (am_mouse_report_floor, am_mouse_report.c:134-139).
 */

static const fk_req_t *nth(uint32_t rq, int n)
{
    int i, k = 0;
    for (i = 0; i < fk_nreq(); i++) {
        if (fk_req(i)->rq == rq) {
            if (k++ == n) {
                return fk_req(i);
            }
        }
    }
    return NULL;
}
static int nreqs(uint32_t rq) { int i, k = 0; for (i = 0; i < fk_nreq(); i++) if (fk_req(i)->rq == rq) k++; return k; }

/* the first used non-hub slot with a HID pipe (a device that is not driven has pk 0 everywhere) */
static usbh_slot_t *dslot(void)
{
    uint32_t w;
    for (w = 0u; w < USBH_SLOTS; w++) {
        if (S.s[w].used && !S.s[w].is_hub && S.s[w].p[0].dci != 0u) return &S.s[w];
    }
    return NULL;
}

/* ---- the arm monitor: what had happened when the mouse pipe was first armed (MJ-6.4: the mount BEFORE the first arm; the first frame of the stream is the attach) ---------------- */
static int armed_seen, mount_at_arm, prot_at_arm;
static uint32_t wr_at_arm;
static uint8_t pk_at_arm;
static void arm_monitor(uint64_t ms)
{
    usbh_pipe_t *m = mpipe();
    (void)ms;
    if (!armed_seen && m != NULL && m->armed) {
        armed_seen = 1;
        mount_at_arm = (int)PT(TP_MOUNT);
        prot_at_arm = nclass_of(DK_MOUSE, RQ_PROT);
        wr_at_arm = fk_cells()->kbw.wr;
        pk_at_arm = m->pk;
    }
}

/* ---- FP1 (the good path): SET_PROTOCOL(boot) only, no SET_IDLE, no SET_REPORT; mount before the arm; the attach first; pk 1 (MJ-6.1-6.4) ---------------------------------------------- */
static void scn_mouse_seq(void)
{
    fu_scenario_t sc; const fk_req_t *q; static const uint8_t r1[3] = { 0, 5, 5 };
    step_t st[] = { REPB(40, 0, 1, r1) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); armed_seen = 0; per_step = arm_monitor; run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    CHK(armed_seen, "the mouse pipe was never armed");
    CHK(mount_at_arm == 1, "mount counted %d at the first arm (want 1: E16 mounts BEFORE arming)", mount_at_arm);
    CHK(prot_at_arm == 1, "SET_PROTOCOL requests answered when the first arm was seen: %d (want 1: E18 before E16)", prot_at_arm);
    CHK(wr_at_arm == 5u, "wr %u at the first arm (want 5: DEV_STATUS attached is the first frame)", wr_at_arm);
    CHK(pk_at_arm == 1u, "pk %u at the first arm (want 1)", pk_at_arm);
    CHK(nreqs(RQ_PROT) == 1 && nreqs(RQ_IDLE) == 0 && nreqs(RQ_REPT) == 0 && nclass_kinds(DK_MOUSE) == 1, "class requests to the mouse: protocol %d idle %d report %d total %d (want 1 0 0 1: no SET_IDLE for a mouse, MJ-6.2)",
        nreqs(RQ_PROT), nreqs(RQ_IDLE), nreqs(RQ_REPT), nclass_kinds(DK_MOUSE));
    if ((q = nth(RQ_PROT, 0)) != NULL) {
        CHK(q->rt == 0x21u && q->wv == 0u && q->wi == 0u && q->wl == 0u && q->data == -1, "SET_PROTOCOL fields rt 0x%02X wv %u wi %u wl %u", q->rt, q->wv, q->wi, q->wl);
        check_trbs(q, 0x00000B21u, 0u, 0x00000840u, 0x00011020u);
    } else CHK(0, "no SET_PROTOCOL");
    CHK(PT(TP_PROT_OK) == 1 && PT(TP_PROT_STALL) == 0 && PT(TP_PROT_FAIL) == 0, "prot %u/%u/%u (want 1/0/0)", PT(TP_PROT_OK), PT(TP_PROT_STALL), PT(TP_PROT_FAIL));
    CHK(PT(TP_MOUNT) == 1 && PT(TP_UNMOUNT) == 0 && PT(TP_SKIP) == 0, "mount/unmount/skip %u/%u/%u", PT(TP_MOUNT), PT(TP_UNMOUNT), PT(TP_SKIP));
    CHK(mpipe() != NULL && kpipe() == NULL && ppipe() == NULL, "pk 1 on the mouse pipe only");
    CHK(PT(TP_REP) == 1 && PT(TP_SHORT) == 0, "rep %u short %u", PT(TP_REP), PT(TP_SHORT));
    check_core("D01 T00 X01 Y01");
    CHK(count("[USBH] err") == 0, "an err record on a clean enumeration");
}

/* ---- the converter through the glue: buttons, motion, the order BTN DX DY; the sign mapping is the identity (MJ-1.4 (b), MJ-6.8); FP4 (4- and 5-byte reports), FP3 (short) ------------ */
static void scn_mouse_frames(void)
{
    fu_scenario_t sc;
    static const uint8_t a[3] = { 0, 5, 5 }, bp[3] = { 1, 0, 0 }, bn[3] = { 0, 0, 0 }, neg[3] = { 0, 0xFB, 0xFB }, both[3] = { 3, 5, 0xFB };
    step_t st[] = { REPB(40, 0, 1, a), REPB(80, 0, 1, bp), REPB(120, 0, 1, bn), REPB(160, 0, 1, neg), REPB(200, 0, 1, both), REPB(240, 0, 1, bn) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    check_core("D01 T00 X01 Y01 T01 T00 XFF YFF T03 X01 YFF T00");
    CHK(PT(TP_REP) == 6, "rep %u (want 6)", PT(TP_REP));
    CHK(pm.btn == 0u && pm.ptr_present, "model: btn %u present %d", pm.btn, (int)pm.ptr_present);
}
static void scn_mouse_long_short(void)       /* FP3, FP4: 4- and 5-byte reports are fed whole and read past the wheel; a 2-byte report is counted and ignored */
{
    fu_scenario_t sc;
    static const uint8_t r3[3] = { 0, 5, 5 }, r4[4] = { 0, 5, 5, 3 }, r5[5] = { 0, 5, 5, 2, 1 }, r2[2] = { 1, 5 };
    step_t st[] = { REPB(40, 0, 1, r3), REPB(80, 0, 1, r4), REPB(120, 0, 1, r5), REPB(160, 0, 1, r2), REPB(200, 0, 1, r3) };
    base(&sc); add(&sc, DK_MOUSE8, 1, 300); run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    check_core("D01 T00 X01 Y01 X01 Y01 X01 Y01 X01 Y01");
    CHK(PT(TP_SHORT) == 1 && PT(TP_REP) == 4, "short %u rep %u (want 1, 4)", PT(TP_SHORT), PT(TP_REP));
}
static void scn_mouse_clamp(void)              /* the residual and the clamp, hand-derived: 127 and -128 counts at CPI 1000: 25400/1000 = 25 rest 400 ... */
{
    fu_scenario_t sc;
    static const uint8_t r[3] = { 0, 0x7F, 0x80 };
    step_t st[] = { REPB(40, 0, 1, r), REPB(80, 0, 1, r), REPB(120, 0, 1, r) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    check_core("D01 T00 X19 YE7 X19 YE6 X1A YE7");
}
static void scn_mouse_residual(void)           /* five reports of +1 count: 200 each, the fifth makes 1000 = one Amiga count; nothing before */
{
    fu_scenario_t sc;
    static const uint8_t r[3] = { 0, 1, 0 };
    step_t st[] = { REPB(40, 0, 1, r), REPB(60, 0, 1, r), REPB(80, 0, 1, r), REPB(100, 0, 1, r), REPB(120, 0, 1, r) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    check_core("D01 T00 X01");
}

/* ---- FP1, FP2: SET_PROTOCOL answers (MJ-6.3) -------------------------------------------------------------------------------------------------------------------------------- */
static int inj_done;
static void inject_mouse_when_armed(uint64_t ms)
{
    usbh_slot_t *k = dslot();
    static const uint8_t r[3] = { 0, 5, 5 };
    (void)ms;
    if (!inj_done && k != NULL && k->p[0].armed) { inj_done = 1; fk_report(0, 1, r, 3); }
}
static void scn_mouse_prot_stall(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.kreq_mouse = 1; sc.kreq_mode[1] = FK_STALL; inj_done = 0; per_step = inject_mouse_when_armed; ready_ms = 2000u; run(&sc, st, 0); wire_checks();
    CHK(PT(TP_PROT_OK) == 0 && PT(TP_PROT_STALL) == 1 && PT(TP_PROT_FAIL) == 0, "prot %u/%u/%u (want 0/1/0)", PT(TP_PROT_OK), PT(TP_PROT_STALL), PT(TP_PROT_FAIL));
    CHK(PT(TP_SKIP) == 1, "skip %u", PT(TP_SKIP));
    CHK(has("what=ptrproto n=0"), "no ptrproto note");
    CHK(has("[USBH] hid") && has("rd=skip"), "no HID skip record");
    CHK(mpipe() == NULL && dslot() != NULL && dslot()->used, "pk set on a mouse whose SET_PROTOCOL STALLed, or the device was not kept");
    CHK(PT(TP_MOUNT) == 0 && PT(TP_REP) == 0, "mounted or decoded: mount %u rep %u", PT(TP_MOUNT), PT(TP_REP));
    CHK(dslot() != NULL && dslot()->xfer > 0u, "the interface's reports are not counted (xfer %u)", dslot() ? dslot()->xfer : 0u);
    CHK(wire_n == 0u, "a frame from a mouse that is not driven (%zu bytes)", wire_n);
    CHK(nreqs(RQ_PROT) == 1, "SET_PROTOCOL retried after a STALL (%d attempts: the text picks no retry, MJ-6.3)", nreqs(RQ_PROT));
    CHK(!has("[USBH] gone"), "the device was abandoned");
}
static void scn_mouse_prot_err(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.kreq_mouse = 1; sc.kreq_mode[1] = FK_ERR; sc.run_ms = 6000; ready_ms = 4000u; run(&sc, st, 0); wire_checks();
    CHK(nreqs(RQ_PROT) == 2, "SET_PROTOCOL attempts %d (want 1 + one retry)", nreqs(RQ_PROT));
    CHK(has("act=retry"), "no retry record");
    CHK(count("step=E18") + count("step=18") >= 1, "no err record of step 18");
    CHK(PT(TP_PROT_FAIL) == 1 && PT(TP_PROT_OK) == 0 && PT(TP_PROT_STALL) == 0, "prot %u/%u/%u (want 0/0/1)", PT(TP_PROT_OK), PT(TP_PROT_STALL), PT(TP_PROT_FAIL));
    CHK(has("reason=abandon") && has("act=abandon"), "the device was not abandoned");
    CHK(PT(TP_MOUNT) == 0 && wire_n == 0u, "mounted after E18 failed");
}
static void scn_mouse_prot_timeout(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.kreq_mouse = 1; sc.kreq_mode[1] = FK_TIMEOUT; sc.run_ms = 9000; ready_ms = 8000u; run(&sc, st, 0); wire_checks();
    CHK(nreqs(RQ_PROT) == 2, "SET_PROTOCOL attempts %d", nreqs(RQ_PROT));
    CHK(PT(TP_PROT_FAIL) == 1 && PT(TP_PROT_OK) == 0 && PT(TP_PROT_STALL) == 0, "prot %u/%u/%u", PT(TP_PROT_OK), PT(TP_PROT_STALL), PT(TP_PROT_FAIL));
    CHK(has("reason=abandon") && dslot() == NULL, "the device was not abandoned");
    CHK(PT(TP_MOUNT) == 0 && wire_n == 0u, "mounted after E18 timed out");
}

/* ---- the duties: the floor every 8 ms and the repeat every second, from the worker's tick, never from a completion (MJ-6.5; FP7, FP8; the first-run rule) -------------------------- */
static uint64_t smp_t[4]; static uint32_t smp_fl[4], smp_st[4]; static int smp_n; static uint32_t mount_floor, mount_stat; static int mount_seen;
static void duty_monitor(uint64_t ms)
{
    if (!mount_seen && PT(TP_MOUNT) >= 1u) { mount_seen = 1; mount_floor = PT(TP_FLOOR); mount_stat = PT(TP_STAT); smp_t[0] = ms; smp_fl[0] = PT(TP_FLOOR); smp_st[0] = PT(TP_STAT); smp_n = 1; }
    if (mount_seen && smp_n == 1 && ms >= smp_t[0] + 1000u) { smp_t[1] = ms; smp_fl[1] = PT(TP_FLOOR); smp_st[1] = PT(TP_STAT); smp_n = 2; }
    if (mount_seen && smp_n == 2 && ms >= smp_t[0] + 3000u) { smp_t[2] = ms; smp_fl[2] = PT(TP_FLOOR); smp_st[2] = PT(TP_STAT); smp_n = 3; }
}
static void duty_checks(void)
{
    uint64_t d; uint32_t df, ds;
    CHK(smp_n == 3, "samples %d (the mouse never mounted or the run was too short)", smp_n);
    if (smp_n < 3) return;
    CHK(mount_floor == 0u && mount_stat == 0u, "first-run rule: floor %u stat %u at the step of the mount (want 0 0: no frame at mount, MJ-6.5)", mount_floor, mount_stat);
    d = smp_t[2] - smp_t[1]; df = smp_fl[2] - smp_fl[1]; ds = smp_st[2] - smp_st[1];           /* two seconds, the mouse silent (no report) */
    CHK(df >= 100u * (d / 1000u) && df <= 125u * (d / 1000u + 1u) + 1u, "floor %u frames in %llu ms (want 100..125 a second: 8 ms, from the tick)", df, (unsigned long long)d);
    CHK(ds >= d / 1000u - 1u && ds <= d / 1000u + 1u, "repeat %u frames in %llu ms (want about one a second)", ds, (unsigned long long)d);
    CHK(smp_fl[1] > 0u, "the floor did not start within a second of the mount with NO report ever completing (a tick called from a completion, FP7)");
}
static void scn_mouse_duties(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.run_ms = 5500; mount_seen = 0; smp_n = 0; per_step = duty_monitor; ready_ms = 5400u; run(&sc, st, 0); wire_checks(); clean_wire();
    duty_checks();
    CHK(PT(TP_REP) == 0, "reports %u with a silent mouse", PT(TP_REP));
}
static void scn_mouse_duties_wrap(void)        /* the same with the 64-bit counter starting 1.5 s below its wrap: (int64)(now - next) >= 0 survives it (MJ-6.5) */
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); sc.run_ms = 5500; sc.cnt_off = 0u - (uint64_t)(1500u * 54000u) - 1000u; mount_seen = 0; smp_n = 0; per_step = duty_monitor; ready_ms = 5400u; run(&sc, st, 0); wire_checks(); clean_wire();
    duty_checks();
}

/* ---- FP: unplug with a button held; replug; the mouse's tracker is its own, a mouse unplug never emits the keyboard's STATUS detached (MJ-6.4, MJ-6.9) ----------------------------- */
static int pm_btn_seen;
static void watch_btn(uint64_t ms) { (void)ms; if (pm.btn == 1u) pm_btn_seen = 1; }
static void scn_mouse_unplug(void)
{
    fu_scenario_t sc; static const uint8_t press[3] = { 1, 0, 0 };
    step_t st[] = { REPB(40, 0, 1, press), UNPLUG(200, 0) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); pm_btn_seen = 0; per_step = watch_btn; sc.run_ms = 5000; run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    check_core("D01 T00 T01 D00");
    CHK(pm_btn_seen, "the model never saw the button down");
    CHK(pm.btn == 0u && !pm.ptr_present, "after DEV_STATUS(0): btn %u present %d (the detach clears the mouse's button, MJ-6.9)", pm.btn, (int)pm.ptr_present);
    CHK(PT(TP_MOUNT) == 1 && PT(TP_UNMOUNT) == 1, "mount/unmount %u/%u", PT(TP_MOUNT), PT(TP_UNMOUNT));
    CHK(mpipe() == NULL, "pk not cleared at the unmount");
    CHK(PT(TP_FLOOR) > 0u, "no floor");
    { uint32_t f0 = PT(TP_FLOOR); CHK(f0 < 125u * 5u, "floor %u: it kept running after the unmount (the tick stops when the count is 0)", f0); }
}
static void scn_mouse_replug(void)
{
    fu_scenario_t sc; static const uint8_t press[3] = { 1, 0, 0 }, mv[3] = { 0, 5, 5 };
    step_t st[] = { REPB(40, 0, 1, press), UNPLUG(200, 0) };
    int i;
    base(&sc); i = add(&sc, DK_MOUSE, 1, 300); sc.dev[i].reconnect_ms = 400; sc.run_ms = 7000; run(&sc, st, NSTEP(st)); (void)mv;
    wire_checks(); clean_wire();
    CHK(PT(TP_MOUNT) == 2 && PT(TP_UNMOUNT) == 1, "mount/unmount %u/%u (want 2/1)", PT(TP_MOUNT), PT(TP_UNMOUNT));
    CHK(nreqs(RQ_PROT) == 2 && PT(TP_PROT_OK) == 2, "SET_PROTOCOL on each enumeration (%d, ok %u)", nreqs(RQ_PROT), PT(TP_PROT_OK));
    check_core("D01 T00 T01 D00 D01 T00");     /* the unit was initialised at the unmount: the floor states 0 again after the second attach */
    CHK(pm.ptr_present && pm.btn == 0u, "model after the replug: present %d btn %u", (int)pm.ptr_present, pm.btn);
}
static void scn_mouse_not_keyboard(void)       /* the mouse's unplug emits D00, never the keyboard's STATUS 0; the keyboard stays present (MJ-6.4) */
{
    fu_scenario_t sc; static const uint8_t ka[8] = { 0, 0, 0x04, 0, 0, 0, 0, 0 };
    step_t st[] = { REPB(40, 1, 1, ka), UNPLUG(120, 0) };
    base(&sc); add(&sc, DK_MOUSE, 1, 300); add(&sc, DK_KBD, 3, 300); sc.run_ms = 5000; run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    { static char f[4096]; core_frames(f, sizeof f);
      CHK(ntok(f, "D00") == 1, "D00 count %d", ntok(f, "D00"));
      CHK(ntok(f, "S0") == 0, "the mouse's unplug emitted the keyboard's STATUS detached (frames: %s)", f);
      CHK(ntok(f, "S1") == 1 && ntok(f, "M20") == 1, "keyboard frames: %s", f); }
    CHK(br.present, "the keyboard is not present after the mouse left");
    CHK(KB(KB_UNMOUNT) == 0, "kb_unmount %u", KB(KB_UNMOUNT));
}

/* ---- two mouse interfaces: one attach only; a second report while the slot is occupied is counted pt_lost (R-USB-PTR-MULTI; MJ-8.10 (2)) ------------------------------------------- */
static void scn_mouse_two_ifs(void)
{
    fu_scenario_t sc; static const uint8_t r[3] = { 0, 5, 5 };
    step_t st[] = { REPB(40, 0, 1, r), REPB(60, 0, 2, r) };
    base(&sc); add(&sc, DK_MOUSE2, 1, 300); run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    { static char f[2048]; core_frames(f, sizeof f); CHK(ntok(f, "D01") == 1, "attach frames %d (want 1: the second interface's add returns false)", ntok(f, "D01")); }
    CHK(PT(TP_MOUNT) == 1, "pt_mount %u", PT(TP_MOUNT));
    CHK(PT(TP_REP) == 2, "reports fed %u", PT(TP_REP));
    CHK(nreqs(RQ_PROT) == 2, "SET_PROTOCOL for each of the two interfaces: %d", nreqs(RQ_PROT));
}

/* ======================================== THE JOYSTICK ======================================================================================================================= */
static int armed_p, mount_at_arm_p; static uint32_t wr_at_arm_p;
static void arm_monitor_pad(uint64_t ms)
{
    usbh_pipe_t *p = ppipe();
    (void)ms;
    if (!armed_p && p != NULL && p->armed) { armed_p = 1; mount_at_arm_p = (int)PT(TD_MOUNT); wr_at_arm_p = fk_cells()->kbw.wr; }
}
static const uint8_t PN[9]   = { 0x00, 0x00, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 };
static const uint8_t PL[9]   = { 0x00, 0x00, 0x0F, 0x00, 0x80, 0x80, 0x80, 0x00, 0x00 };
static const uint8_t PL63[9] = { 0x00, 0x00, 0x0F, 0x3F, 0x80, 0x80, 0x80, 0x00, 0x00 };
static const uint8_t PX64[9] = { 0x00, 0x00, 0x0F, 0x40, 0x80, 0x80, 0x80, 0x00, 0x00 };
static const uint8_t PR[9]   = { 0x00, 0x00, 0x0F, 0xFF, 0x80, 0x80, 0x80, 0x00, 0x00 };
static const uint8_t PRC0[9] = { 0x00, 0x00, 0x0F, 0xC0, 0x80, 0x80, 0x80, 0x00, 0x00 };
static const uint8_t PRBF[9] = { 0x00, 0x00, 0x0F, 0xBF, 0x80, 0x80, 0x80, 0x00, 0x00 };
static const uint8_t PF[9]   = { 0x00, 0x00, 0x0F, 0x80, 0x00, 0x80, 0x80, 0x00, 0x00 };
static const uint8_t PB[9]   = { 0x00, 0x00, 0x0F, 0x80, 0xFF, 0x80, 0x80, 0x00, 0x00 };
static const uint8_t PLF[9]  = { 0x00, 0x00, 0x0F, 0x00, 0x00, 0x80, 0x80, 0x00, 0x00 };
static const uint8_t PB1[9]  = { 0x01, 0x00, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 };
static const uint8_t PB2[9]  = { 0x02, 0x00, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 };
static const uint8_t PB12[9] = { 0x03, 0x00, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 };
static const uint8_t PB3[9]  = { 0x04, 0x00, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 };
static const uint8_t PB9[9]  = { 0x00, 0x01, 0x0F, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 };
#define HATR(n, v) static const uint8_t n[9] = { 0x00, 0x00, (v), 0x80, 0x80, 0x80, 0x80, 0x00, 0x00 };
HATR(PH0, 0x00) HATR(PH1, 0x01) HATR(PH2, 0x02) HATR(PH3, 0x03) HATR(PH4, 0x04) HATR(PH5, 0x05) HATR(PH6, 0x06) HATR(PH7, 0x07) HATR(PH8, 0x08)
static const uint8_t PS3[3] = { 0x00, 0x00, 0x0F }, PS1a[1] = { 0x01 }, PS1b[1] = { 0x00 }, PZERO[1] = { 0 };

/* ---- FP: the named Competition Pro: no descriptor request (rd=named), E15 only, mount before the arm, DEV_STATUS 0x03 and no SW_STATE at mount (MJ-7.2-7.6; FP14 on the good side) -------- */
static void scn_pad_named(void)
{
    fu_scenario_t sc; int i;
    step_t st[] = { REPB(40, 0, 1, PL) };
    base(&sc); i = add(&sc, DK_PRO, 4, 300); sc.dev[i].pro_variant_d = 1;   /* it WOULD leave the bus at the request: it is never asked */
    armed_p = 0; per_step = arm_monitor_pad; run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    CHK(armed_p, "the pad pipe was never armed");
    CHK(mount_at_arm_p == 1 && wr_at_arm_p == 5u, "at the first arm: mount %d wr %u (want 1, 5: the attach first)", mount_at_arm_p, wr_at_arm_p);
    CHK(fu_rd_requests(DK_PRO) == 0, "the report descriptor was requested %d times (his D1 a: NEVER)", fu_rd_requests(DK_PRO));
    CHK(has("rd=named"), "no rd=named HID record");
    CHK(!has("vid=0x0738"), "the device changed identity (FP21)");
    CHK(!has("rd=dropped") && !has("rd=skip"), "a dropped or learned-skip record for the named device (FP14)");
    CHK(PT(TD_NAMED) == 1 && PT(TD_MAP) == 1 && PT(TD_OTHER) == 0, "named %u map %u other %u", PT(TD_NAMED), PT(TD_MAP), PT(TD_OTHER));
    CHK(S.ndrop == 0u, "the named device was added to the learned list (ndrop %u): it needs no entry (MJ-7.2)", S.ndrop);
    CHK(nclass_kinds(DK_PRO) == 0, "class requests to the pad: %d (MJ-7.5: SET_CONFIGURATION and nothing else)", nclass_kinds(DK_PRO));
    CHK(ppipe() != NULL && mpipe() == NULL, "pk 2 on the pad pipe only");
    CHK(PT(TD_MOUNT) == 1 && PT(TD_UNSUP) == 0, "pd mount %u unsup %u", PT(TD_MOUNT), PT(TD_UNSUP));
    CHK(!has("rdesc"), "an rdesc record for the named device (MJ-9.3: not asked, not dumped)");
    check_core("D03 W04");
    CHK(pm.sw_present && pm.sw == 4u, "model: sw_present %d sw %u", (int)pm.sw_present, pm.sw);
}

/* ---- T-PADREP through the glue: every vector of MJ-7.8, W only on change, a zero-length report ignored, short reports ---------------------------------------------------------- */
static void scn_pad_vectors(void)
{
    fu_scenario_t sc;
    step_t st[] = {
        REPB(20, 0, 1, PN),   REPB(40, 0, 1, PL),   REPB(60, 0, 1, PL63),  REPB(80, 0, 1, PX64),  REPB(100, 0, 1, PR),   REPB(120, 0, 1, PRC0), REPB(140, 0, 1, PRBF),
        REPB(160, 0, 1, PF),  REPB(180, 0, 1, PB),  REPB(200, 0, 1, PLF),  REPB(220, 0, 1, PB1),  REPB(240, 0, 1, PB2),  REPB(260, 0, 1, PB12), REPB(280, 0, 1, PB3),
        REPB(300, 0, 1, PB9), REPB(320, 0, 1, PH0), REPB(340, 0, 1, PH1),  REPB(360, 0, 1, PH2),  REPB(380, 0, 1, PH3),  REPB(400, 0, 1, PH4),  REPB(420, 0, 1, PH5),
        REPB(440, 0, 1, PH6), REPB(460, 0, 1, PH7), REPB(480, 0, 1, PH8),  REPB(500, 0, 1, PS3),  REPB(520, 0, 1, PB1), REPB(540, 0, 1, PS1a), REPB(560, 0, 1, PS1b),
        REPN(580, 0, 1, PZERO, 0) };
    base(&sc); add(&sc, DK_PRO, 4, 300); sc.run_ms = 5000; run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    check_core("D03 W04 W00 W08 W00 W01 W02 W05 W10 W20 W30 W00 W01 W09 W08 W0A W02 W06 W04 W05 W00 W10 W00");
    CHK(PT(TD_REP) == 28 && PT(TD_CHG) == 22, "pd_rep %u pd_chg %u (want 28 fed, 22 changes; the zero-length report is not fed, MJ-7.7 (a))", PT(TD_REP), PT(TD_CHG));
    CHK(PT(TD_LOST) == 0 && PT(TD_DROP) == 0, "lost %u drop %u", PT(TD_LOST), PT(TD_DROP));
    CHK(pm.sw == 0u, "model sw %u", pm.sw);
}

/* ---- unplug with a direction held: only DEV_STATUS 0x02, no SW_STATE(0); the model clears the switch word (MJ-7.10, FP) ---------------------------------------------------------- */
static int sw_seen4;
static void watch_sw(uint64_t ms) { (void)ms; if (pm.sw == 4u) sw_seen4 = 1; }
static void scn_pad_unplug(void)
{
    fu_scenario_t sc; step_t st[] = { REPB(40, 0, 1, PL), UNPLUG(200, 0) };
    base(&sc); add(&sc, DK_PRO, 4, 300); sw_seen4 = 0; per_step = watch_sw; sc.run_ms = 5000; run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    check_core("D03 W04 D02");
    CHK(sw_seen4, "the model never saw the direction held");
    CHK(pm.sw == 0u && !pm.sw_present, "after DEV_STATUS(2): sw %u present %d", pm.sw, (int)pm.sw_present);
    CHK(PT(TD_MOUNT) == 1 && PT(TD_UNMOUNT) == 1 && ppipe() == NULL, "pd mount/unmount %u/%u", PT(TD_MOUNT), PT(TD_UNMOUNT));
}
static void scn_pad_replug(void)               /* the unplug and replug returns 0079:181C (S2b #54-#59), named again, last state forgotten: the same report is sent again */
{
    fu_scenario_t sc; int i;
    step_t st[] = { REPB(40, 0, 1, PL), UNPLUG(200, 0), REPB(900, 0, 1, PL) };
    base(&sc); i = add(&sc, DK_PRO, 4, 300); sc.dev[i].reconnect_ms = 300; sc.run_ms = 6000; run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    check_core("D03 W04 D02 D03 W04");
    CHK(count("rd=named") == 2 && fu_rd_requests(DK_PRO) == 0 && !has("vid=0x0738"), "named twice %d, requests %d", count("rd=named"), fu_rd_requests(DK_PRO));
    CHK(PT(TD_MOUNT) == 2 && PT(TD_UNMOUNT) == 1, "pd mount/unmount %u/%u", PT(TD_MOUNT), PT(TD_UNMOUNT));
}

/* ---- ptt: absent / wrong magic / wrong maplen: the pad is disabled, the named skip is NOT consulted, the descriptor is asked and (the device being "other") dumped (MJ-4.3, MJ-4.5, FP14, FP15) ---- */
static void ptt_off_case(int mode, int variant_d)
{
    fu_scenario_t sc; int i;
    step_t st[] = { REPB(40, 0, 1, PL) };
    base(&sc); i = add(&sc, DK_PRO, 4, 300); sc.dev[i].pro_variant_d = variant_d; if (variant_d) sc.dev[i].reconnect_ms = 300; sc.run_ms = 6000;
    ptt_mode = mode; ready_ms = 5000u; run(&sc, st, NSTEP(st)); wire_checks();
    CHK(has("what=ptt"), "no ptt note");
    CHK(PT(TD_MAP) == 0 && PT(TD_NAMED) == 0, "pd_map %u pd_named %u (want 0 0)", PT(TD_MAP), PT(TD_NAMED));
    CHK(fu_rd_requests(DK_PRO) >= 1, "the named skip was taken without the table (requests %d)", fu_rd_requests(DK_PRO));
    CHK(ppipe() == NULL, "a pad pipe without the table");
    CHK(!has("rd=named"), "rd=named without the table");
    CHK(wire_n == 0u, "frames from a pad that is not driven: %zu bytes", wire_n);
    CHK(PT(TD_MOUNT) == 0, "pd_mount %u", PT(TD_MOUNT));
}
static void scn_ptt_absent(void)    { ptt_off_case(PTT_ABSENT, 0); }
static void scn_ptt_badmagic(void)  { ptt_off_case(PTT_BADMAGIC, 0); }
static void scn_ptt_badlen(void)    { ptt_off_case(PTT_BADLEN, 0); CHK(has("what=ptt"), "no note"); }
/* the cold-plug signature of S2b WITHOUT the named rule (the table absent): FP14, FP21: it leaves at the request and returns as 0738:2217, whose class 3/0/0 interface is "other" (MJ-7.13) */
static void scn_ptt_absent_switches(void)
{
    ptt_off_case(PTT_ABSENT, 1);
    CHK(has("rd=dropped"), "no rd=dropped record (FP14)");
    CHK(has("vid=0x0738") && has("pid=0x2217"), "no dev record of 0738:2217 (FP21)");
    CHK(PT(TD_OTHER) >= 1, "pd_other %u: the returned identity is an other 3/0/0 interface", PT(TD_OTHER));
}

/* ---- the refused pad (ptt.state 2): DEV_STATUS 0x06 ONCE, not armed, no unmount frame, the named skip still taken (MJ-7.11) ------------------------------------------------------- */
static void scn_pad_refused(void)
{
    fu_scenario_t sc; step_t st[] = { REPB(40, 0, 1, PL), UNPLUG(300, 0) };
    base(&sc); add(&sc, DK_PRO, 4, 300); ptt_mode = PTT_STATE2; ready_ms = 1500u; sc.run_ms = 4500; run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    check_core("D06");
    CHK(PT(TD_UNSUP) == 1 && PT(TD_MAP) == 2, "pd_unsup %u pd_map %u (want 1, 2)", PT(TD_UNSUP), PT(TD_MAP));
    CHK(has("rd=named") && fu_rd_requests(DK_PRO) == 0, "the named skip is taken even when the walk failed");
    CHK(PT(TD_MOUNT) == 0 && PT(TD_UNMOUNT) == 0, "pd mount/unmount %u/%u (the tracker is not added to)", PT(TD_MOUNT), PT(TD_UNMOUNT));
    CHK(PT(TD_REP) == 0, "pd_rep %u: a refused pad is not armed", PT(TD_REP));
    CHK(fk_pending(0, 1) == 1, "the queued report was taken by a pipe that must not be armed (%d pending)", fk_pending(0, 1));
}

/* ---- FP: another device's class 3/0/0 interface sends NOTHING; a held direction in the pad survives its mount; dump of the receiver's two interfaces (MJ-7.12, MJ-9) --------------- */
static int parse_rdesc(int ifn, uint32_t *len_out, uint32_t *sum_out, uint8_t *bytes, int cap)   /* the rdesc lines of interface ifn of the transcript: record count, bytes, len */
{
    const char *p = tx; int n = 0; uint32_t sum = 0u, nb = 0u;
    *len_out = 0u;
    while ((p = strstr(p, "[USBH] rdesc ")) != NULL) {
        unsigned slot, i2, off, len; char hex[64]; int got;
        const char *e = strchr(p, '\n');
        got = sscanf(p, "[USBH] rdesc t=%*u slot=%u if=%u off=%u len=%u hex=%63s", &slot, &i2, &off, &len, hex);   /* the printer puts t= after the name in EVERY record (usb0_format_rec); MJ-9.1's sample line omits it */
        if (got != 5) got = sscanf(p, "[USBH] rdesc slot=%u if=%u off=%u len=%u hex=%63s", &slot, &i2, &off, &len, hex);
        p += 12;
        if (got != 5 || (int)i2 != ifn) { if (e == NULL) break; continue; }
        { size_t h; for (h = 0; h + 1u < strlen(hex); h += 2u) { unsigned v; sscanf(hex + h, "%2x", &v); if (off + nb % 16u < (unsigned)cap) bytes[off + (nb % 16u)] = (uint8_t)v; sum += v; nb++; } }
        *len_out = len; n++;
    }
    *sum_out = sum;
    return n;
}
static int parse_rdsum(int ifn, uint32_t *rdlen, uint32_t *rdsum)
{
    const char *p = tx;
    while ((p = strstr(p, "[USBH] hid ")) != NULL) {
        unsigned slot, i2, len, sum; unsigned long long t;
        if (sscanf(p, "[USBH] hid t=%llu slot=%u if=%u rdlen=%u rdsum=0x%x", &t, &slot, &i2, &len, &sum) == 5 && (int)i2 == ifn) { *rdlen = len; *rdsum = sum; return 1; }
        p += 11;
    }
    return 0;
}
static void scn_other_3_0_0(void)
{
    fu_scenario_t sc; step_t st[] = { REPB(40, 0, 1, PL) };
    uint32_t len, sum, rl, rs; uint8_t b[512]; int n, i;
    base(&sc); add(&sc, DK_PRO, 4, 300); add(&sc, DK_RECV, 3, 1800); sc.run_ms = 5000; run(&sc, st, NSTEP(st)); wire_checks(); clean_wire();
    { static char f[4096]; core_frames(f, sizeof f);
      CHK(ntok(f, "D06") == 0 && ntok(f, "D02") == 0, "a DEV_STATUS from an interface that is not the pad (frames: %s)", f);
      CHK(ntok(f, "D03") == 1 && ntok(f, "W04") == 1, "pad frames: %s", f); }
    CHK(pm.sw_present && pm.sw == 4u, "the held direction did not survive the receiver's mount: sw %u present %d", pm.sw, (int)pm.sw_present);
    CHK(PT(TD_OTHER) == 2 && PT(TD_NAMED) == 1, "pd_other %u pd_named %u (want 2: if1 and if2; 1)", PT(TD_OTHER), PT(TD_NAMED));
    CHK(fu_rd_requests(DK_RECV) == 3, "the receiver's descriptors requested %d times (as P3: all three)", fu_rd_requests(DK_RECV));
    n = parse_rdesc(1, &len, &sum, b, (int)sizeof b);
    CHK(n == 12 && len == 177u, "if1: %d records len %u (want 12, 177)", n, len);
    CHK(parse_rdsum(1, &rl, &rs) && rl == 177u && rs == sum, "if1: printed sum %u, HID LEN record rdsum %u rdlen %u (MJ-9.2)", sum, rs, rl);
    for (i = 0; i < 177; i++) { if (b[i] != (uint8_t)(i * 7u + 1u)) { CHK(0, "if1 byte %d is 0x%02X (want 0x%02X)", i, b[i], (uint8_t)(i * 7u + 1u)); break; } }
    n = parse_rdesc(2, &len, &sum, b, (int)sizeof b);
    CHK(n == 2 && len == 20u, "if2: %d records len %u (want 2, 20)", n, len);
    CHK(parse_rdsum(2, &rl, &rs) && rs == sum, "if2: sum %u rdsum %u", sum, rs);
    n = parse_rdesc(0, &len, &sum, b, (int)sizeof b);
    CHK(n == 0, "the keyboard interface (3/1/1) was dumped: %d records (MJ-9.3: class 3/0/0 only)", n);
}

/* ---- MJ-9: the descriptor dump of one 3/0/0 interface for each length of the spec's list (records ceil(len/16) up to 16, the bytes, the sum identity for len <= 256) ------------------ */
static void dump_case(int len)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    uint32_t pl, ps, rl = 0u, rs = 0u; uint8_t b[512]; int n, want, i, bad = 0;
    base(&sc); add(&sc, DK_GEN3, 1, 300); sc.gen_rdlen = len; sc.run_ms = 3000; ready_ms = 2500u; memset(b, 0, sizeof b); run(&sc, st, 0); wire_checks();
    n = parse_rdesc(0, &pl, &ps, b, (int)sizeof b);
    want = len == 0 ? 0 : (len + 15) / 16; if (want > 16) want = 16;
    CHK(n == want, "len %d: %d rdesc records (want %d)", len, n, want);
    if (len > 0) {
        CHK(pl == (uint32_t)len, "len %d: printed len %u", len, pl);
        for (i = 0; i < len && i < 256; i++) if (b[i] != (uint8_t)(i * 7u)) { bad = 1; break; }
        CHK(!bad, "len %d: byte %d is 0x%02X, want 0x%02X (chunk packing or order)", len, i, b[i < 512 ? i : 0], (uint8_t)(i * 7u));
        if (len <= 256) {
            CHK(parse_rdsum(0, &rl, &rs) && rl == (uint32_t)len && rs == ps, "len %d: printed sum %u, HID LEN record rdlen %u rdsum %u", len, ps, rl, rs);
        }
    }
    CHK(PT(TD_OTHER) == 1, "len %d: pd_other %u", len, PT(TD_OTHER));
    CHK(wire_n == 0u, "len %d: a frame from an interface that is not driven", len);
    CHK(!has("[USBH] gone"), "len %d: device removed", len);
}
static void scn_dump_0(void)   { dump_case(0); }
static void scn_dump_1(void)   { dump_case(1); }
static void scn_dump_15(void)  { dump_case(15); }
static void scn_dump_16(void)  { dump_case(16); }
static void scn_dump_17(void)  { dump_case(17); }
static void scn_dump_256(void) { dump_case(256); }
static void scn_dump_257(void) { dump_case(257); }

/* ---- E18 for {3,1,2} only; E17 never for a mouse; the keyboard's own requests unchanged beside a mouse and a pad ------------------------------------------------------------------- */
static void scn_requests_by_class(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); add(&sc, DK_KBD, 3, 300); add(&sc, DK_MOUSE, 1, 300); add(&sc, DK_PRO, 4, 300); sc.run_ms = 5000; run(&sc, st, 0); wire_checks(); clean_wire();
    CHK(nclass_of(DK_MOUSE, RQ_PROT) == 1 && nclass_of(DK_MOUSE, RQ_IDLE) == 0 && nclass_of(DK_MOUSE, RQ_REPT) == 0, "mouse requests");
    CHK(nclass_of(DK_PRO, 0u) == 0, "requests to the pad: %d", nclass_of(DK_PRO, 0u));
    CHK(nclass_of(DK_KBD, RQ_IDLE) == 1 && nclass_of(DK_KBD, RQ_PROT) == 1 && nclass_of(DK_KBD, RQ_REPT) == 1, "the keyboard's E17, E18 and the LED request are R0573's: %d %d %d", nclass_of(DK_KBD, RQ_IDLE), nclass_of(DK_KBD, RQ_PROT), nclass_of(DK_KBD, RQ_REPT));
}

static const scn_t SCNA[] = {
    { "mouse_seq", "FP1, MJ-6.1, MJ-6.2, MJ-6.4 (E18 only, mount before arm, attach first)", scn_mouse_seq },
    { "mouse_frames", "MJ-6.7, MJ-6.8 (BTN DX DY, identity signs)", scn_mouse_frames },
    { "mouse_long_short", "FP3, FP4", scn_mouse_long_short },
    { "mouse_clamp", "MJ-6.8 (127, -128, residuals)", scn_mouse_clamp },
    { "mouse_residual", "MJ-6.8 (five times 200 is one count)", scn_mouse_residual },
    { "mouse_prot_stall", "FP1, MJ-6.3 (STALL: not driven, no retry)", scn_mouse_prot_stall },
    { "mouse_prot_err", "FP2, MJ-6.3 (error: one retry, abandon)", scn_mouse_prot_err },
    { "mouse_prot_timeout", "FP2", scn_mouse_prot_timeout },
    { "mouse_duties", "FP7, FP8, MJ-6.5 (floor, repeat, first-run, tick not from a completion)", scn_mouse_duties },
    { "mouse_duties_wrap", "MJ-6.5 (the counter's wrap)", scn_mouse_duties_wrap },
    { "mouse_unplug", "MJ-6.9, FP (a held button released by the detach)", scn_mouse_unplug },
    { "mouse_replug", "MJ-6.9 (a second mount, the unit re-initialised)", scn_mouse_replug },
    { "mouse_not_keyboard", "MJ-6.4 (the mouse tracker is its own)", scn_mouse_not_keyboard },
    { "mouse_two_ifs", "MJ-6.4, R-USB-PTR-MULTI", scn_mouse_two_ifs },
    { "pad_named", "MJ-7.2-7.6, FP14 (good side), D1 a", scn_pad_named },
    { "pad_vectors", "T-PADREP through the glue, MJ-7.7, MJ-7.8", scn_pad_vectors },
    { "pad_unplug", "MJ-7.10", scn_pad_unplug },
    { "pad_replug", "MJ-7.10, S2b #54-#59", scn_pad_replug },
    { "ptt_absent", "FP15, MJ-4.3", scn_ptt_absent },
    { "ptt_badmagic", "FP15, MJ-4.3", scn_ptt_badmagic },
    { "ptt_badlen", "FP15, MJ-4.5", scn_ptt_badlen },
    { "ptt_absent_switches", "FP14, FP21 (the S2b signature without the rule), MJ-7.13", scn_ptt_absent_switches },
    { "pad_refused", "MJ-7.11", scn_pad_refused },
    { "other_3_0_0", "MJ-7.12, MJ-9, FP (nothing sent for another device)", scn_other_3_0_0 },
    { "dump_0", "MJ-9", scn_dump_0 }, { "dump_1", "MJ-9", scn_dump_1 }, { "dump_15", "MJ-9", scn_dump_15 }, { "dump_16", "MJ-9", scn_dump_16 },
    { "dump_17", "MJ-9", scn_dump_17 }, { "dump_256", "MJ-9", scn_dump_256 }, { "dump_257", "MJ-9 (the 256-byte bound)", scn_dump_257 },
    { "requests_by_class", "MJ-6.1, MJ-7.5", scn_requests_by_class },
    { NULL, NULL, NULL }
};
