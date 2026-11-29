/*
 * test_usbk_scn.inc - R0573 Gate 3, T-KBD: the scenarios (included by test_usbk_glue.c). Each states the rows of KB-14.1 and KB-17.4 it covers.
 * Expected frames are written by hand from the units' rules (am_hid_report.c's four steps, am_kbd_state.c, am_keymap.c's table) and, for the long
 * sequences, from an oracle instance of the same units fed the same reports; the glue is what is under test.
 * Keys: HID 0x04 a -> $20, 0x05 b -> $35, 0x06 c -> $33, 0x07 d -> $22, 0x08 e -> $12, 0x09 f -> $23, 0x0A g -> $24, 0x0B h -> $25, 0x0C i -> $17,
 * 0x0D j -> $26, 0x0E k -> $27, 0x0F l -> $28, 0x39 Caps -> $62, 0x45 F12 -> HOST 0x10; modifiers: LCtrl/RCtrl $63, LShift $60, RShift $61,
 * LAlt $64, RAlt $65, LGUI $66, RGUI $67 (HID modifier bits 0..7 = LCtrl LShift LAlt LGUI RCtrl RShift RAlt RGUI).
 */

/* ---- common end-of-run checks: the wire's own identities (KB-13.5 I1, I2, I5) ------------------------------------------------------ */
static void wire_checks(void)
{
    usb_cells_t *c = fk_cells();

    finish_drain();
    CHK(c->kbw.wr == KB(KB_WR), "wr %u != the producer's own copy kb_wr %u", c->kbw.wr, KB(KB_WR));
    CHK(KB(KB_WR) == 5u * KB(KB_FR), "kb_wr %u != 5 * kb_fr %u (I1)", KB(KB_WR), KB(KB_FR));
    CHK(wire_n == c->kbw.wr, "drained %zu bytes, wr %u", wire_n, c->kbw.wr);
    CHK(br.bad_frame == 0u && br.bad_sync == 0u, "bad_frame %u bad_sync %u", br.bad_frame, br.bad_sync);
}

/* the arm monitor of the first scenario: how many class requests had been answered, and what the wire held, when the first keyboard TD was armed */
static int armed_seen, reqs_at_arm, mount_at_arm;
static uint32_t wr_at_arm;
static void arm_monitor(uint64_t ms)
{
    usbh_slot_t *k = kslot();
    (void)ms;
    if (!armed_seen && k != NULL && k->p[0].kbd && k->p[0].armed) {
        armed_seen = 1;
        reqs_at_arm = fk_nreq();
        mount_at_arm = (int)KB(KB_MOUNT);
        wr_at_arm = fk_cells()->kbw.wr;
    }
}

static const uint8_t K_A[8]  = { 0, 0, 0x04, 0, 0, 0, 0, 0 };

/* ---- F-seq, F22 (the literals of KB-7.7 through the non-coherent fake), F-LED at mount ----------------------------------------------- */
static void scn_seq(void)
{
    fu_scenario_t sc; const fk_req_t *q; int i;
    step_t st[] = { REP(0, 0, 1, 0, 0x04, 0, 0, 0, 0, 0), REP(30, 0, 1, 0, 0, 0, 0, 0, 0, 0) };
    base(&sc); armed_seen = 0; per_step = arm_monitor; run(&sc, st, NSTEP(st)); wire_checks();
    CHK(armed_seen, "the keyboard pipe was never armed");
    CHK(reqs_at_arm >= 2 && reqs_at_arm <= 3, "class requests answered when the first arm was seen: %d (SET_IDLE and SET_PROTOCOL before it; the LED job may already have started)", reqs_at_arm);
    CHK(mount_at_arm == 1, "mount counted %d at the first arm (want 1: E16 mounts BEFORE arming)", mount_at_arm);
    CHK(wr_at_arm == 5u, "wr %u at the first arm (want 5: STATUS attached is the first frame)", wr_at_arm);
    CHK(fk_nreq() == 3, "%d class requests (want idle, protocol, report)", fk_nreq());
    for (i = 0; i < fk_nreq(); i++) CHK(fk_req(i)->wi == 0u, "request %d to interface %u (the 3/0/0 interface is never touched)", i, fk_req(i)->wi);
    if ((q = nth(RQ_IDLE, 0)) != NULL) {
        CHK(q->rt == 0x21u && q->wv == 0u && q->wl == 0u && q->data == -1, "SET_IDLE fields");
        check_trbs(q, 0x00000A21u, 0u, 0x00000840u, 0, 0, 0, 0x00011020u);
    } else CHK(0, "no SET_IDLE");
    if ((q = nth(RQ_PROT, 0)) != NULL) {
        CHK(q->rt == 0x21u && q->wv == 0u && q->wl == 0u && q->data == -1, "SET_PROTOCOL fields");
        check_trbs(q, 0x00000B21u, 0u, 0x00000840u, 0, 0, 0, 0x00011020u);
    } else CHK(0, "no SET_PROTOCOL");
    CHK(nth(RQ_IDLE, 0) != NULL && nth(RQ_PROT, 0) != NULL && nth(RQ_REPT, 0) != NULL, "all three requests seen");
    for (i = 0; i < fk_nreq() - 1; i++) CHK(fk_req(i)->ms <= fk_req(i + 1)->ms, "requests out of order");
    CHK(fk_req(0)->rq == RQ_IDLE && fk_req(1)->rq == RQ_PROT && fk_req(2)->rq == RQ_REPT, "order is E17 SET_IDLE, E18 SET_PROTOCOL, then the LED (E19)");
    if ((q = nth(RQ_REPT, 0)) != NULL) {
        CHK(q->rt == 0x21u && q->wv == 0x0200u && q->wl == 1u && q->data == 0, "SET_REPORT fields: wValue 0x%04X wLength %u byte %d", q->wv, q->wl, q->data);
        check_trbs(q, 0x02000921u, 0x00010000u, 0x00020840u, 1, 0x00000000u, 0x00000C40u, 0x00011020u);
    }
    CHK(KB(KB_IDLE_OK) == 1 && KB(KB_IDLE_STALL) == 0 && KB(KB_IDLE_FAIL) == 0, "idle %u/%u/%u", KB(KB_IDLE_OK), KB(KB_IDLE_STALL), KB(KB_IDLE_FAIL));
    CHK(KB(KB_PROT_OK) == 1 && KB(KB_PROT_STALL) == 0 && KB(KB_PROT_FAIL) == 0, "prot");
    CHK(KB(KB_MOUNT) == 1 && KB(KB_UNMOUNT) == 0 && KB(KB_SKIP) == 0, "mount/unmount/skip");
    CHK(KB(KB_LED_SENT) == 1 && KB(KB_LED_OK) == 1 && KB(KB_LED_STALL) == 0 && KB(KB_LED_FAIL) == 0 && KB(KB_LED_LAST) == 0, "led %u/%u/%u/%u/%u",
        KB(KB_LED_SENT), KB(KB_LED_OK), KB(KB_LED_STALL), KB(KB_LED_FAIL), KB(KB_LED_LAST));
    CHK(kslot() != NULL && kslot()->p[0].kbd == 1 && kslot()->p[1].kbd == 0, "kbd flag on the 3/1/1 pipe only");
    CHK(KB(KB_REP) == 2 && KB(KB_SHORT) == 0 && KB(KB_DROP) == 0, "rep %u short %u drop %u", KB(KB_REP), KB(KB_SHORT), KB(KB_DROP));
    check_frames("S1 M20 B20");
    CHK(br.present == false || nev > 0, "bridge");
    CHK(count("[USBH] err") == 0, "an err record on a clean enumeration");
    /* the one published snapshot after quiescence: kb_wr == 5 * kb_fr, equal to the live counters (I1) */
    CHK(fk_cells()->stat.kb[KB_FR] == 3u && fk_cells()->stat.kb[KB_WR] == 15u, "stat.kb fr %u wr %u", fk_cells()->stat.kb[KB_FR], fk_cells()->stat.kb[KB_WR]);
    CHK((fk_cells()->stat.seq & 1u) == 0u, "seqlock odd at rest");
}

/* ---- F1: no boot keyboard enumerated (3/0/0 and 3/1/2 only) -------------------------------------------------------------------------- */
static void scn_no_kbd(void)
{
    fu_scenario_t sc; uint32_t i, nz = 0;
    step_t st[1] = { { 0 } };
    base(&sc); sc.ndev = 2;
    sc.dev[0] = (fu_devspec_t){ DK_PRO, 0, 1, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    sc.dev[1] = (fu_devspec_t){ DK_MOUSE, 0, 2, 300, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
    run(&sc, st, 0);
    wire_checks();
    for (i = 0; i < USB_KB_N; i++) nz += KB(i) != 0u;
    CHK(nz == 0u, "%u kb counters not zero with no boot keyboard", nz);
    CHK(fk_nreq() == 0, "class requests sent to a device that is no boot keyboard: %d", fk_nreq());
    CHK(wire_n == 0u && !br.present, "wire not empty");
    CHK(S.ndev >= 2u, "devices enumerated: %u", S.ndev);
}

/* ---- F2: SET_IDLE STALL tolerated ----------------------------------------------------------------------------------------------------- */
static void scn_idle_stall(void)
{
    fu_scenario_t sc;
    step_t st[] = { REP(0, 0, 1, 0, 0x04, 0, 0, 0, 0, 0) };
    base(&sc); sc.kreq_mode[0] = FK_STALL; run(&sc, st, NSTEP(st)); wire_checks();
    CHK(KB(KB_IDLE_OK) == 0 && KB(KB_IDLE_STALL) == 1 && KB(KB_IDLE_FAIL) == 0, "idle %u/%u/%u (want 0/1/0)", KB(KB_IDLE_OK), KB(KB_IDLE_STALL), KB(KB_IDLE_FAIL));
    CHK(KB(KB_PROT_OK) == 1, "prot ok %u", KB(KB_PROT_OK));
    CHK(nreqs(RQ_IDLE) == 1, "SET_IDLE retried after a STALL (%d)", nreqs(RQ_IDLE));
    CHK(KB(KB_REP) == 1 && KB(KB_MOUNT) == 1, "still driven: rep %u mount %u", KB(KB_REP), KB(KB_MOUNT));
    CHK(count("[USBH] err") == 0 && !has("[USBH] gone"), "an err or gone record after a tolerated STALL");
    check_frames("S1 M20");
    /* behind the TT the STALL halts EP0: Clear_TT_Buffer once, direction IN (the Status stage of a request with no Data stage) */
    CHK(fk_nctt() == 1 && (fk_ctt(0)->wv >> 15) == 1u, "Clear_TT_Buffer count %d", fk_nctt());
    CHK(kslot() != NULL && kslot()->used, "device removed");
}

/* ---- F3: SET_PROTOCOL STALL: skipped ----------------------------------------------------------------------------------------------------- */
static int inj_done;
static void inject_when_armed(uint64_t ms)
{
    usbh_slot_t *k = kslot();
    static const uint8_t r[8] = { 0, 0, 0x04, 0, 0, 0, 0, 0 };
    (void)ms;
    if (!inj_done && k != NULL && k->p[0].armed) {
        inj_done = 1;
        fk_report(0, 1, r, 8);
    }
}
static void scn_prot_stall(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); sc.kreq_mode[1] = FK_STALL; inj_done = 0; per_step = inject_when_armed; run(&sc, st, 0); wire_checks();
    CHK(KB(KB_PROT_OK) == 0 && KB(KB_PROT_STALL) == 1 && KB(KB_PROT_FAIL) == 0, "prot %u/%u/%u (want 0/1/0)", KB(KB_PROT_OK), KB(KB_PROT_STALL), KB(KB_PROT_FAIL));
    CHK(KB(KB_SKIP) == 1, "skip %u", KB(KB_SKIP));
    CHK(KB(KB_IDLE_OK) == 1, "idle ok %u", KB(KB_IDLE_OK));
    CHK(has("what=kbdproto n=0"), "no kbdproto note");
    CHK(has("[USBH] hid") && has("rd=skip"), "no HID skip record");
    CHK(kslot() != NULL && kslot()->p[0].kbd == 0 && kslot()->used, "kbd flag set or device not kept");
    CHK(KB(KB_MOUNT) == 0 && KB(KB_REP) == 0, "mounted or decoded: mount %u rep %u", KB(KB_MOUNT), KB(KB_REP));
    CHK(kslot() != NULL && kslot()->xfer > 0u, "the interface's reports are not counted (xfer %u)", kslot() ? kslot()->xfer : 0u);
    CHK(wire_n == 0u && !br.present, "wire not empty (kbd_present false)");
    CHK(nreqs(RQ_REPT) == 0, "a LED request for a skipped interface");
    CHK(!has("what=led"), "led note");
}

/* ---- F4: E17 / E18 error or timeout through the TT ----------------------------------------------------------------------------------------- */
static void scn_idle_timeout(void)
{
    fu_scenario_t sc; step_t st[] = { REP(0, 0, 1, 0, 0x04, 0, 0, 0, 0, 0) };
    base(&sc); sc.kreq_mode[0] = FK_TIMEOUT; sc.run_ms = 9000; run(&sc, st, NSTEP(st)); wire_checks();
    CHK(nreqs(RQ_IDLE) == 2, "SET_IDLE attempts %d (want 1 + one retry)", nreqs(RQ_IDLE));
    CHK(KB(KB_IDLE_FAIL) == 1 && KB(KB_IDLE_OK) == 0 && KB(KB_IDLE_STALL) == 0, "idle %u/%u/%u (want 0/0/1)", KB(KB_IDLE_OK), KB(KB_IDLE_STALL), KB(KB_IDLE_FAIL));
    CHK(KB(KB_PROT_OK) == 1 && KB(KB_MOUNT) == 1 && KB(KB_REP) == 1, "the keyboard is kept: prot ok %u mount %u rep %u", KB(KB_PROT_OK), KB(KB_MOUNT), KB(KB_REP));
    CHK(count("step=E17") + count("step=17") >= 1, "no err record of step 17");
    CHK(has("act=retry"), "no retry record");
    CHK(!has("[USBH] gone"), "the device was abandoned");
    CHK(fk_nctt() == 0, "Clear_TT_Buffer after a timeout (%d)", fk_nctt());
    check_frames("S1 M20");
}
static void scn_idle_err(void)
{
    fu_scenario_t sc; step_t st[] = { REP(0, 0, 1, 0, 0x04, 0, 0, 0, 0, 0) };
    base(&sc); sc.kreq_mode[0] = FK_ERR; sc.run_ms = 6000; run(&sc, st, NSTEP(st)); wire_checks();
    CHK(nreqs(RQ_IDLE) == 2, "SET_IDLE attempts %d", nreqs(RQ_IDLE));
    CHK(KB(KB_IDLE_FAIL) == 1 && KB(KB_PROT_OK) == 1 && KB(KB_MOUNT) == 1 && KB(KB_REP) == 1, "idle fail %u prot ok %u mount %u rep %u", KB(KB_IDLE_FAIL), KB(KB_PROT_OK), KB(KB_MOUNT), KB(KB_REP));
    CHK(fk_nctt() == 2 && (fk_ctt(0)->wv >> 15) == 1u && (fk_ctt(1)->wv >> 15) == 1u, "Clear_TT_Buffer %d times (want 2, direction IN: no Data stage)", fk_nctt());
    CHK(has("act=retry"), "no retry record");
}
static void scn_prot_timeout(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); sc.kreq_mode[1] = FK_TIMEOUT; sc.run_ms = 9000; run(&sc, st, 0); wire_checks();
    CHK(nreqs(RQ_PROT) == 2, "SET_PROTOCOL attempts %d", nreqs(RQ_PROT));
    CHK(KB(KB_PROT_FAIL) == 1 && KB(KB_PROT_OK) == 0 && KB(KB_PROT_STALL) == 0, "prot %u/%u/%u (want 0/0/1)", KB(KB_PROT_OK), KB(KB_PROT_STALL), KB(KB_PROT_FAIL));
    CHK(has("reason=abandon"), "the device was not abandoned");
    CHK(kslot() == NULL, "the abandoned device's slot is still used");
    CHK(KB(KB_MOUNT) == 0 && wire_n == 0u, "mounted after E18 failed");
    CHK(has("act=abandon"), "no abandon err record");
}

/* ---- F5: wrong-length reports ------------------------------------------------------------------------------------------------------------ */
static void scn_wrong_len(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPL(0, 0, 1, 5, 0, 0, 0x04, 0, 0, 0, 0), REPL(2, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0), REP(4, 0, 1, 0, 0x04, 0, 0, 0, 0, 0) };
    base(&sc); run(&sc, st, NSTEP(st)); wire_checks();
    CHK(KB(KB_SHORT) == 2 && KB(KB_REP) == 1, "short %u rep %u (want 2 and 1)", KB(KB_SHORT), KB(KB_REP));
    CHK(KB(KB_PROT_OK) == 1, "prot ok");
    check_frames("S1 M20");
    CHK(kslot() != NULL && kslot()->p[0].armed, "pipe not re-armed after short reports");
}

/* ---- F6: ErrorRollOver in all six slots ----------------------------------------------------------------------------------------------------- */
static void scn_rollover(void)
{
    fu_scenario_t sc; oracle_t o;
    step_t st[] = { REP(0, 0, 1, 0, 0x04, 0, 0, 0, 0, 0),
                    REP(2, 0, 1, 0x02, 1, 1, 1, 1, 1, 1),       /* LShift, all six slots ErrorRollOver */
                    REP(4, 0, 1, 0, 0, 0, 0, 0, 0, 0) };
    base(&sc); run(&sc, st, NSTEP(st)); wire_checks();
    check_frames("S1 M20 M60 B20 B60");
    or_init(&o); or_attach(&o);
    or_report(&o, st[0].rep); or_report(&o, st[1].rep); or_report(&o, st[2].rep); or_strip(&o);
    CHK(strcmp(o.s, "S1 M20 M60 B20 B60") == 0, "oracle %s", o.s);
    CHK(KB(KB_REP) == 3 && KB(KB_EDGE) == 4, "rep %u edge %u (the unit's four edges)", KB(KB_REP), KB(KB_EDGE));
}

/* ---- F16: first report after a mount holds keys; F12 held at mount ----------------------------------------------------------------------------- */
static void scn_first_report(void)
{
    fu_scenario_t sc;
    step_t st[] = { REP(0, 0, 1, 0x02, 0x04, 0x45, 0, 0, 0, 0) };    /* LShift, a, F12 */
    base(&sc); run(&sc, st, NSTEP(st)); wire_checks();
    check_frames("S1 M60 M20 H10");
    CHK(br.host == 1u && nhost == 1, "host packets %u / sink %d (one MENU)", br.host, nhost);
}

/* ---- F19: F12 gives one HOST frame, no key ------------------------------------------------------------------------------------------------------ */
static void scn_f12(void)
{
    fu_scenario_t sc;
    step_t st[] = { REP(0, 0, 1, 0, 0x45, 0, 0, 0, 0, 0), REP(2, 0, 1, 0, 0, 0, 0, 0, 0, 0), REP(4, 0, 1, 0, 0x45, 0, 0, 0, 0, 0), REP(6, 0, 1, 0, 0, 0, 0, 0, 0, 0) };
    base(&sc); run(&sc, st, NSTEP(st)); wire_checks();
    check_frames("S1 H10 H10");
    CHK(nev == 1 && evs[0].kind == AM_KBD_EV_STATUS, "key events reached the bridge: %d", nev);
    CHK(nhost == 2, "menu sink %d", nhost);
}

/* ---- F17: Caps Lock press, release, press, release; the LED on each change ---------------------------------------------------------------------- */
static void scn_caps(void)
{
    fu_scenario_t sc; const fk_req_t *q;
    step_t st[] = { REP(0, 0, 1, 0, 0x39, 0, 0, 0, 0, 0), REP(20, 0, 1, 0, 0, 0, 0, 0, 0, 0), REP(40, 0, 1, 0, 0x39, 0, 0, 0, 0, 0), REP(60, 0, 1, 0, 0, 0, 0, 0, 0, 0) };
    base(&sc); sc.run_ms = 5000; run(&sc, st, NSTEP(st));
    wire_checks();
    check_frames("S1 M62 B62");
    CHK(nreqs(RQ_REPT) == 3, "SET_REPORT count %d (mount, on, off)", nreqs(RQ_REPT));
    q = nth(RQ_REPT, 0); CHK(q != NULL && q->data == 0, "mount LED byte");
    q = nth(RQ_REPT, 1); CHK(q != NULL && q->data == 2, "LED on byte %d", q ? q->data : -1);
    if (q != NULL) check_trbs(q, 0x02000921u, 0x00010000u, 0x00020840u, 1, 0x00000002u, 0x00000C40u, 0x00011020u);
    q = nth(RQ_REPT, 2); CHK(q != NULL && q->data == 0, "LED off byte %d", q ? q->data : -1);
    if (q != NULL) check_trbs(q, 0x02000921u, 0x00010000u, 0x00020840u, 1, 0x00000000u, 0x00000C40u, 0x00011020u);
    CHK(KB(KB_LED_SENT) == 3 && KB(KB_LED_OK) == 3 && KB(KB_LED_LAST) == 0, "led %u/%u last %u", KB(KB_LED_SENT), KB(KB_LED_OK), KB(KB_LED_LAST));
}

/* Caps Lock with the request in flight: the LED byte sent is the last (coalesced) */
static void scn_caps_inflight(void)
{
    fu_scenario_t sc; const fk_req_t *q;
    step_t st[] = { REP(0, 0, 1, 0, 0x39, 0, 0, 0, 0, 0), REP(10, 0, 1, 0, 0, 0, 0, 0, 0, 0), REP(20, 0, 1, 0, 0x39, 0, 0, 0, 0, 0), REP(30, 0, 1, 0, 0, 0, 0, 0, 0, 0) };
    base(&sc); sc.kreq_mode[2] = FK_SLOW; sc.kreq_delay_ms = 200; sc.run_ms = 5000; ready_mode = 1; run(&sc, st, NSTEP(st)); wire_checks();
    check_frames("S1 M62 B62");
    CHK(nreqs(RQ_REPT) == 2, "SET_REPORT count %d (the mount's, then ONE coalesced request)", nreqs(RQ_REPT));
    q = nth(RQ_REPT, 0); CHK(q != NULL && q->data == 0, "first byte");
    q = nth(RQ_REPT, 1); CHK(q != NULL && q->data == 0, "the coalesced request sends the last value (off): %d", q ? q->data : -1);
    CHK(KB(KB_LED_SENT) == 2 && KB(KB_LED_LAST) == 0, "led sent %u last %u", KB(KB_LED_SENT), KB(KB_LED_LAST));
    CHK(S.qn == 0u && S.cur.kind == J_NONE, "jobs left");
}
static void scn_caps_inflight_on(void)
{
    fu_scenario_t sc; const fk_req_t *q;
    step_t st[] = { REP(0, 0, 1, 0, 0x39, 0, 0, 0, 0, 0), REP(10, 0, 1, 0, 0, 0, 0, 0, 0, 0) };
    base(&sc); sc.kreq_mode[2] = FK_SLOW; sc.kreq_delay_ms = 200; sc.run_ms = 5000; ready_mode = 1; run(&sc, st, NSTEP(st)); wire_checks();
    check_frames("S1 M62");
    CHK(nreqs(RQ_REPT) == 2, "SET_REPORT count %d", nreqs(RQ_REPT));
    q = nth(RQ_REPT, 1); CHK(q != NULL && q->data == 2, "on byte %d", q ? q->data : -1);
    CHK(KB(KB_LED_LAST) == 2, "led last %u", KB(KB_LED_LAST));
}

/* the LED sent at mount with the current lock: the lock persists across a detach (KB-8.4) */
static int led_done2(void) { return KB(KB_LED_OK) >= 2u; }
static void scn_caps_replug(void)
{
    fu_scenario_t sc; const fk_req_t *q;
    step_t st[] = { REP(0, 0, 1, 0, 0x39, 0, 0, 0, 0, 0), WAIT(led_done2), UNPLUG(20, 0) };
    base(&sc); sc.dev[0].reconnect_ms = 400; sc.run_ms = 9000; run(&sc, st, NSTEP(st)); wire_checks();
    check_frames("S1 M62 S0 S1");
    CHK(KB(KB_MOUNT) == 2 && KB(KB_UNMOUNT) == 1, "mount %u unmount %u", KB(KB_MOUNT), KB(KB_UNMOUNT));
    CHK(nreqs(RQ_REPT) == 3, "SET_REPORT count %d (mount, on, mount again)", nreqs(RQ_REPT));
    q = nth(RQ_REPT, 2); CHK(q != NULL && q->data == 2, "the LED re-sent at the second mount carries the lock: %d", q ? q->data : -1);
    CHK(br.present, "bridge absent after the replug");
}

/* ---- F18, KB-11.5: the reset combo, with the lock on ---------------------------------------------------------------------------------------------- */
static void scn_reset_combo(void)
{
    fu_scenario_t sc; oracle_t o; int i;
    step_t st[] = { REP(0, 0, 1, 0, 0x39, 0, 0, 0, 0, 0),
                    REP(60, 0, 1, 0x89, 0, 0, 0, 0, 0, 0),      /* Ctrl, LGUI, RGUI */
                    REP(62, 0, 1, 0x89, 0, 0, 0, 0, 0, 0),       /* the same report: nothing */
                    REP(64, 0, 1, 0x09, 0, 0, 0, 0, 0, 0),       /* RGUI released: re-arms */
                    REP(66, 0, 1, 0x89, 0, 0, 0, 0, 0, 0),       /* completes again: one more RESET */
                    REP(68, 0, 1, 0, 0, 0, 0, 0, 0, 0),
                    REP(70, 0, 1, 0, 0x39, 0, 0, 0, 0, 0) };    /* Caps: the unit's lock was never cleared, so this turns it OFF */
    base(&sc); sc.run_ms = 5000; run(&sc, st, NSTEP(st)); wire_checks();
    check_frames("S1 M62 M63 M66 R M67 B67 R M67 B63 B66 B67 B62");
    CHK(nreset == 2, "bridge resets %d (one per combo)", nreset);
    or_init(&o); or_attach(&o); for (i = 0; i < 7; i++) or_report(&o, st[i].rep); or_strip(&o);
    CHK(strcmp(o.s, "S1 M62 M63 M66 R M67 B67 R M67 B63 B66 B67 B62") == 0, "oracle %s", o.s);
    /* KB-11.5: the combo does not clear the lock; the LED stays lit through it: requests are mount 0, on 2, then off 0 (after the second Caps press only) */
    CHK(nreqs(RQ_REPT) == 3, "SET_REPORT count %d", nreqs(RQ_REPT));
    CHK(nth(RQ_REPT, 1) != NULL && nth(RQ_REPT, 1)->data == 2 && nth(RQ_REPT, 2) != NULL && nth(RQ_REPT, 2)->data == 0, "LED bytes");
    CHK(nth(RQ_REPT, 2) != NULL && nth(RQ_REPT, 2)->ms > nth(RQ_REPT, 1)->ms + 50u, "an LED request followed the combo");
}

/* ---- F11: unplug with a key held ------------------------------------------------------------------------------------------------------------------ */
static void scn_unplug_held(void)
{
    fu_scenario_t sc;
    step_t st[] = { REP(0, 0, 1, 0, 0x04, 0, 0, 0, 0, 0), UNPLUG(40, 0) };
    base(&sc); sc.run_ms = 5000; run(&sc, st, NSTEP(st)); wire_checks();
    check_frames("S1 M20 S0");
    CHK(KB(KB_FR) == 3 && KB(KB_MOUNT) == 1 && KB(KB_UNMOUNT) == 1, "fr %u (kb_fr + 1 for the detach) mount %u/%u", KB(KB_FR), KB(KB_MOUNT), KB(KB_UNMOUNT));
    CHK(has("reason=detach"), "no gone/detach record");
    CHK(!br.present, "kbd_present still true");
    /* the bridge's BREAK for the held code: MAKE 20, then the release-all's BREAK 20, then STATUS detached */
    CHK(nev >= 4 && evs[1].kind == AM_KBD_EV_MAKE && evs[1].code == 0x20 && evs[2].kind == AM_KBD_EV_BREAK && evs[2].code == 0x20 && evs[3].kind == AM_KBD_EV_STATUS,
        "bridge events: %d", nev);
    CHK(kslot() == NULL, "slot not freed");
}

/* ---- F12: unplug during SET_REPORT; the purge ------------------------------------------------------------------------------------------------------------- */
static void scn_unplug_setreport(void)
{
    fu_scenario_t sc; int i;
    step_t st[] = { UNPLUG(20, 0) };
    base(&sc); sc.kreq_mode[2] = FK_SLOW; sc.kreq_delay_ms = 3000; sc.run_ms = 6000; ready_mode = 1; run(&sc, st, NSTEP(st)); wire_checks();
    check_frames("S1 S0");
    CHK(KB(KB_LED_SENT) == 1 && KB(KB_LED_OK) == 0, "led sent %u ok %u", KB(KB_LED_SENT), KB(KB_LED_OK));
    CHK(KB(KB_LED_STALL) + KB(KB_LED_FAIL) <= 1u, "led outcome counted twice");
    CHK(kslot() == NULL, "slot not freed");
    CHK(S.cur.kind == J_NONE && S.qn == 0u, "jobs left: cur %u qn %u", S.cur.kind, S.qn);
    for (i = 0; i < 2; i++) CHK(!(S.o[i].kind == OP_XFER && !S.o[i].done), "op %d pending (kind %u)", i, S.o[i].kind);
    CHK(has("reason=detach"), "removal record");
}

static int purge_pushed, purge_ws, purge_stale;
static void purge_probe(uint64_t ms)
{
    (void)ms;
    if (!purge_pushed && S.cur.kind == J_REMOVE && S.s[S.cur.ws].used) {
        purge_pushed = 1;
        purge_ws = S.cur.ws;
        usbh_job_push(J_KBDLED, (uint32_t)purge_ws, 0u, 0u);       /* a LED job queued behind the running removal */
    }
    if (purge_pushed && !S.s[purge_ws].used && usbh_job_queued(J_KBDLED, (uint32_t)purge_ws, 0u)) {
        purge_stale = 1;                                         /* the freed slot still has its LED job queued: the purge missed it */
    }
}
static void scn_purge(void)
{
    fu_scenario_t sc; step_t st[] = { UNPLUG(20, 0) };
    base(&sc); purge_pushed = purge_stale = 0; per_step = purge_probe; sc.run_ms = 6000;
    run(&sc, st, NSTEP(st)); wire_checks();
    CHK(purge_pushed, "no removal ever ran");
    CHK(!purge_stale, "a J_KBDLED stayed queued on a freed slot");
    CHK(KB(KB_LED_SENT) == 1, "the purged job ran: led sent %u", KB(KB_LED_SENT));
    CHK(S.qn == 0u && S.cur.kind == J_NONE, "jobs left");
    /* the purge itself, called on the worker's state as the run left it (the in-run order cannot show it: usbh_kbdled_run also ends a job on a freed slot) */
    CHK(usbh_job_queued(J_KBDLED, 1u, 0u) == 0 && usbh_job_queued(J_KBDLED, 2u, 0u) == 0, "queue not empty before the direct purge test");
    usbh_job_push(J_KBDLED, 1u, 0u, 0u); usbh_job_push(J_KBDLED, 2u, 0u, 0u); usbh_job_push(J_HUBCHG, 1u, 0u, 0u);
    usbh_job_purge(1u);
    CHK(!usbh_job_queued(J_KBDLED, 1u, 0u), "usbh_job_purge left a J_KBDLED of the freed slot queued (KB-8.6)");
    CHK(usbh_job_queued(J_KBDLED, 2u, 0u), "usbh_job_purge dropped another slot's J_KBDLED");
}

/* ---- the pipe reset limit disarms the pipe: unmount (KB-9.3) ----------------------------------------------------------------------------------------------- */
static void arm_errors(void) { ((fu_scenario_t *)fu_sc)->int_err_ms = (int)fu_now_ms(); }
static void scn_disarm(void)
{
    fu_scenario_t sc;
    step_t st[] = { REP(0, 0, 1, 0, 0x04, 0, 0, 0, 0, 0), FN(40, arm_errors) };
    base(&sc); sc.int_err_kind = DK_KBD; sc.int_err_n = 4; sc.int_err_ms = 0; sc.run_ms = 6000; run(&sc, st, NSTEP(st)); wire_checks();
    if (getenv("KDBG")) printf("%s\n", tx);
    check_frames("S1 M20 S0");
    CHK(has("act=disarm"), "no disarm record");
    CHK(KB(KB_UNMOUNT) == 1, "unmount %u", KB(KB_UNMOUNT));
    CHK(kslot() != NULL && kslot()->p[0].disarmed == 1 && kslot()->p[0].kbd == 0, "pipe state: disarmed %u kbd %u", kslot() ? kslot()->p[0].disarmed : 9, kslot() ? kslot()->p[0].kbd : 9);
    CHK(!br.present && nev >= 4 && evs[2].kind == AM_KBD_EV_BREAK, "the held key was not released through the bridge");
}

/* ---- F9-ish / F10: DEAD publishes the unmount frame BEFORE usbh_dead's publication (KB-9.5, M2) --------------------------------------------------------------- */
static void arm_hse(void) { ((fu_scenario_t *)fu_sc)->hse_at_ms = (int)fu_now_ms(); }
static void arm_guard(void) { S.guard = 1u; }       /* the seam's guard: the worker's next step declares DEAD (guard) from usbh_worker_step itself, with NO publication after usbh_dead's */
static void dead_case(void (*arm)(void), uint32_t why, const char *whys)
{
    fu_scenario_t sc; usb_cells_t *c = fk_cells(); char want[32];
    step_t st[] = { REP(0, 0, 1, 0, 0x04, 0, 0, 0, 0, 0), FN(40, arm) };
    base(&sc); sc.run_ms = 6000; run(&sc, st, NSTEP(st)); wire_checks();
    CHK(S.phase == USB_ST_DEAD && S.dead_why == why, "phase %u why %u", S.phase, S.dead_why);
    check_frames("S1 M20 S0");
    CHK(c->stat.state == USB_ST_DEAD, "the published state is not DEAD");
    CHK(c->stat.kb[KB_WR] == 5u * c->stat.kb[KB_FR], "DEAD snapshot: kb_wr %u != 5 * kb_fr %u (I1c)", c->stat.kb[KB_WR], c->stat.kb[KB_FR]);
    CHK(c->stat.kb[KB_WR] == c->kbw.wr, "DEAD snapshot kb_wr %u lags wr %u: the unmount frame was published after usbh_dead's publication", c->stat.kb[KB_WR], c->kbw.wr);
    CHK(c->stat.kb[KB_UNMOUNT] == 1u && c->stat.kb[KB_FR] == 3u, "snapshot unmount %u fr %u", c->stat.kb[KB_UNMOUNT], c->stat.kb[KB_FR]);
    CHK(!br.present && nev >= 4 && evs[2].kind == AM_KBD_EV_BREAK && evs[2].code == 0x20, "release-all did not follow");
    snprintf(want, sizeof want, "why=%s", whys);
    CHK(has("[USBH] dead") && has(want), "no DEAD record '%s'", want);
}
static void scn_dead(void) { dead_case(arm_guard, USBH_WHY_GUARD, "guard"); }
static void scn_dead_hse(void) { dead_case(arm_hse, USBH_WHY_HSE, "hse"); }

/* ---- the worst report of KB-6.7 through the stage -------------------------------------------------------------------------------------------------------------- */
static void scn_worst(void)
{
    fu_scenario_t sc; oracle_t o; char buf[600];
    step_t st[] = { REP(0, 0, 1, 0x66, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09),     /* LShift LAlt RShift RAlt, keys a-f */
                    REP(5, 0, 1, 0x89, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F) };  /* LCtrl LGUI RGUI, keys g-l: 6 + 4 + 3 + RESET + 6 */
    base(&sc); run(&sc, st, NSTEP(st)); wire_checks();
    snprintf(buf, sizeof buf, "S1 M60 M64 M61 M65 M20 M35 M33 M22 M12 M23 "
             "B20 B35 B33 B22 B12 B23 B60 B64 B61 B65 M63 M66 R M67 M24 M25 M17 M26 M27 M28");
    check_frames(buf);
    CHK(KB(KB_FR) == 31 && KB(KB_DROP) == 0, "fr %u drop %u (1 + 10 + 20 frames)", KB(KB_FR), KB(KB_DROP));
    CHK(fk_cells()->kbw.wr == 155u, "wr %u (155 bytes: the worst report is 100)", fk_cells()->kbw.wr);
    CHK(S.kb.stage_over == 0 && S.kb.stage_n == 0 && S.phase != USB_ST_DEAD, "stage state after the worst report");
    or_init(&o); or_attach(&o); or_report(&o, st[0].rep); or_report(&o, st[1].rep); or_strip(&o);
    CHK(strcmp(o.s, buf) == 0, "oracle %s", o.s);
}

/* ---- the stage guard (KB-6.5) ------------------------------------------------------------------------------------------------------------------------------------ */
static void poke_stage(void) { S.kb.stage_n = 126u; }
static void scn_stage_guard(void)
{
    fu_scenario_t sc; usb_cells_t *c = fk_cells();
    step_t st[] = { FN(0, poke_stage), REP(0, 0, 1, 0, 0x04, 0, 0, 0, 0, 0) };
    base(&sc); run(&sc, st, NSTEP(st)); wire_checks();
    CHK(S.phase == USB_ST_DEAD && S.dead_why == USBH_WHY_KBD, "phase %u why %u (want DEAD, kbd)", S.phase, S.dead_why);
    CHK(has("what=kbstage n=128"), "no kbstage note with n = 128");
    CHK(has("why=kbd"), "no DEAD why kbd");
    CHK(S.kb.stage_n == 0u && S.kb.stage_fr == 0u && S.kb.stage_over == 0u, "the stage was not reset: n %u fr %u over %u", S.kb.stage_n, S.kb.stage_fr, S.kb.stage_over);
    check_frames("S1 S0");                                   /* the overrun group is discarded; DEAD's unmount goes out through a clean stage */
    CHK(c->stat.kb[KB_WR] == 5u * c->stat.kb[KB_FR] && c->stat.kb[KB_WR] == c->kbw.wr, "DEAD snapshot kb_wr %u fr %u wr %u", c->stat.kb[KB_WR], c->stat.kb[KB_FR], c->kbw.wr);
    CHK(KB(KB_UNMOUNT) == 1, "unmount %u", KB(KB_UNMOUNT));
    CHK(count("[USBH] dead") == 1, "DEAD logged %d times (re-entry)", count("[USBH] dead"));
}
static void poke_over_hse(void) { S.kb.stage_over = 1u; S.kb.stage_n = 7u; S.kb.stage_fr = 1u; arm_guard(); }
static void scn_dead_discards_overrun(void)
{
    fu_scenario_t sc;
    step_t st[] = { FN(40, poke_over_hse) };
    base(&sc); sc.run_ms = 6000; run(&sc, st, NSTEP(st)); wire_checks();
    CHK(S.phase == USB_ST_DEAD && S.dead_why == USBH_WHY_GUARD, "phase %u why %u", S.phase, S.dead_why);
    check_frames("S1 S0");
    CHK(fk_cells()->stat.kb[KB_WR] == fk_cells()->kbw.wr, "DEAD snapshot lags");
    CHK(!has("kbstage"), "usbh_kbd_dead noted an overrun (it only discards)");
    CHK(S.kb.stage_over == 0u && S.kb.stage_n == 0u, "overrun group kept");
}

/* ---- F28: kbt not written or a wrong magic ------------------------------------------------------------------------------------------------------------------------ */
static void magic_case(uint32_t m, const char *note)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } }; uint32_t i, nz = 0;
    base(&sc); magic_use = 1; magic_override = m; inj_done = 0; per_step = inject_when_armed; run(&sc, st, 0); wire_checks();
    CHK(S.kb.enabled == 0u, "glue enabled with magic 0x%08X", m);
    CHK(has(note), "no note '%s'", note);
    for (i = 0; i < USB_KB_N; i++) nz += KB(i) != 0u;
    CHK(nz == 0u, "%u counters not zero", nz);
    CHK(fk_nreq() == 0, "class requests sent with the glue disabled: %d", fk_nreq());
    CHK(wire_n == 0u && !br.present, "wire not empty");
    CHK(kslot() != NULL && kslot()->p[0].kbd == 0 && kslot()->xfer > 0u && kslot()->p[0].armed, "the host stack is affected: xfer %u", kslot() ? kslot()->xfer : 0u);
    CHK(S.phase != USB_ST_DEAD, "DEAD");
}
static void scn_magic_wrong(void) { magic_case(0x12345678u, "what=kbt n=0x12345678"); }
static void scn_magic_zero(void) { magic_case(0u, "what=kbt n=0x00000000"); }

/* ---- F13, F40: SET_REPORT fails behind the TT: STALL and timeout on the data stage and on the status stage ------------------------------------------------------ */
static void led_fail_case(int mode, int stage)
{
    fu_scenario_t sc; char want[64];
    step_t st[] = { REP(0, 0, 1, 0, 0x04, 0, 0, 0, 0, 0), REP(5, 0, 1, 0, 0, 0, 0, 0, 0, 0), REP(10, 0, 1, 0, 0x05, 0, 0, 0, 0, 0) };
    base(&sc); sc.kreq_mode[2] = mode; sc.kreq_stage[2] = stage; sc.run_ms = 9000; run(&sc, st, NSTEP(st)); wire_checks();
    CHK(nreqs(RQ_REPT) == 1, "SET_REPORT attempts %d (never retried)", nreqs(RQ_REPT));
    CHK(KB(KB_LED_SENT) == 1 && KB(KB_LED_OK) == 0, "led sent %u ok %u", KB(KB_LED_SENT), KB(KB_LED_OK));
    if (mode == FK_STALL) {
        CHK(KB(KB_LED_STALL) == 1 && KB(KB_LED_FAIL) == 0, "led stall %u fail %u", KB(KB_LED_STALL), KB(KB_LED_FAIL));
        CHK(fk_nctt() == 1, "Clear_TT_Buffer %d times (once per halting failure)", fk_nctt());
        if (fk_nctt() >= 1) {
            uint32_t wv = fk_ctt(0)->wv;
            CHK((wv >> 15) == (stage == 1 ? 0u : 1u), "Clear_TT_Buffer wValue 0x%04X: bit 15 = %u, want %u (%s stage)", wv, wv >> 15, stage == 1 ? 0u : 1u, stage == 1 ? "data, OUT" : "status, IN");
            CHK((wv & 0xFu) == 0u, "endpoint number %u", wv & 0xFu);
            CHK(wv == fk_ctt(0)->expect, "wValue 0x%04X != the failed transaction's 0x%04X", wv, fk_ctt(0)->expect);
            CHK(fk_ctt(0)->tt_busy == 1, "the TT was not busy when cleared");
        }
        snprintf(want, sizeof want, "what=led n=6 byte=0 if=0");
    } else {
        CHK(KB(KB_LED_FAIL) == 1 && KB(KB_LED_STALL) == 0, "led stall %u fail %u", KB(KB_LED_STALL), KB(KB_LED_FAIL));
        CHK(fk_nctt() == 0, "Clear_TT_Buffer after a timeout (%d)", fk_nctt());
        snprintf(want, sizeof want, "what=led n=255 byte=0 if=0");
    }
    CHK(has(want), "no note '%s'", want);
    CHK(count("what=led") == 1, "led noted %d times (once)", count("what=led"));
    /* the keyboard pipes keep re-arming after the failed request */
    check_frames("S1 M20 B20 M35");
    CHK(KB(KB_REP) == 3 && kslot() != NULL && kslot()->p[0].armed && kslot()->used, "pipes: rep %u", KB(KB_REP));
    CHK(!has("[USBH] gone"), "the device was removed");
}
static void scn_led_stall_data(void) { led_fail_case(FK_STALL, 1); }
static void scn_led_stall_status(void) { led_fail_case(FK_STALL, 2); }
static void scn_led_timeout_data(void) { led_fail_case(FK_TIMEOUT, 1); }
static void scn_led_timeout_status(void) { led_fail_case(FK_TIMEOUT, 2); }

/* an IN control op's fail_dir is unchanged: the configuration descriptor fails at its IN data stage behind the TT (R0568 N29's mechanism) */
static void scn_in_op_unchanged(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); sc.tt_fail_kind = DK_KBD; sc.run_ms = 6000; run(&sc, st, 0); wire_checks();
    CHK(fk_nctt() >= 1, "no Clear_TT_Buffer for the failed IN data stage");
    CHK(fk_nctt() >= 1 && (fk_ctt(0)->wv >> 15) == 1u && fk_ctt(0)->wv == fk_ctt(0)->expect, "IN data stage: wValue 0x%04X", fk_nctt() ? fk_ctt(0)->wv : 0u);
    CHK(KB(KB_MOUNT) == 1 && KB(KB_PROT_OK) == 1, "the keyboard did not mount after the retry");
}

/* ---- F7, F29: ring full, the pipe held, drain resumes it; no key lost -------------------------------------------------------------------------------------------------- */
static int hr_i, hr_held_seen, hr_phase;
static uint64_t hr_t;
static uint32_t hr_room_at_hold;
static oracle_t hr_or;
#define HR_N 120
static void hr_report(int i, uint8_t *r)
{
    memset(r, 0, 8);
    r[2] = (i & 1) ? 0 : (uint8_t)(0x04 + (i / 2) % 20);
}
static void hr_step(uint64_t ms)
{
    usbh_slot_t *k = kslot();
    uint8_t r[8];

    if (hr_phase == 0 && !kbd_ready()) return;
    if (hr_phase == 0) { hr_phase = 1; drain_on = 0; hr_t = ms; or_init(&hr_or); or_attach(&hr_or); }
    if (hr_phase == 1) {
        if (fk_pending(0, 1) == 0 && hr_i < HR_N) {
            hr_report(hr_i, r); fk_report(0, 1, r, 8); or_report(&hr_or, r); hr_i++;
        }
        if (k != NULL && k->p[0].held && !hr_held_seen) {
            hr_held_seen = 1;
            hr_room_at_hold = room();
            hr_t = ms;
            hr_phase = 2;
        }
    } else if (hr_phase == 2 && ms >= hr_t + 50u) {
        /* held for 50 ms: no TD outstanding, the device keeps its report */
        CHK(k->p[0].held == 1 && k->p[0].armed == 0, "held pipe: held %u armed %u", k->p[0].held, k->p[0].armed);
        CHK(KB(KB_HOLD) == 1, "hold counted %u times in one episode", KB(KB_HOLD));
        CHK(room() < 100u, "room %u while held", room());
        CHK(fk_pending(0, 1) == 1, "the device's report did not wait: %d pending", fk_pending(0, 1));
        drain_on = 1;
        hr_phase = 3;
    } else if (hr_phase == 3 && hr_i < HR_N) {
        if (fk_pending(0, 1) == 0) { hr_report(hr_i, r); fk_report(0, 1, r, 8); or_report(&hr_or, r); hr_i++; }
    }
}
static void scn_hold_resume(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); sc.run_ms = 6000; hr_i = hr_held_seen = hr_phase = 0; per_step = hr_step; run(&sc, st, 0); wire_checks();
    CHK(hr_held_seen, "the pipe was never held (ring never below 100 bytes)");
    CHK(hr_room_at_hold < 100u && hr_room_at_hold >= 90u, "room at hold %u (the 83rd frame leaves 97)", hr_room_at_hold);
    CHK(hr_i == HR_N, "reports pushed %d", hr_i);
    CHK(KB(KB_REP) == HR_N && KB(KB_DROP) == 0, "rep %u drop %u (no key lost)", KB(KB_REP), KB(KB_DROP));
    or_strip(&hr_or);
    { static char got[1u << 15]; frames(got, sizeof got); CHK(strcmp(got, hr_or.s) == 0, "the 120 reports' frames differ from the oracle's"); }
    CHK(kslot() != NULL && kslot()->p[0].armed && kslot()->p[0].held == 0, "the pipe did not resume");
    CHK(br.seq_gaps == 0u, "seq gaps %u", br.seq_gaps);
}

/* a second keyboard plugged while the ring is full: its FIRST arm (E16) is held, then resumed (KB-6.9 (1)) */
static int e16_phase, e16_held_seen, e16_i;
static void e16_step(uint64_t ms)
{
    usbh_slot_t *k = kslot();
    uint8_t r[8];
    static uint64_t tdrain;
    uint32_t w;

    if (e16_phase == 0 && !kbd_ready()) return;
    if (e16_phase == 0) { e16_phase = 1; drain_on = 0; }
    if (e16_phase == 1) {
        if (fk_pending(0, 1) == 0 && e16_i < 100) { hr_report(e16_i, r); fk_report(0, 1, r, 8); e16_i++; }
        if (KB(KB_MOUNT) >= 2u) {
            for (w = 0u; w < USBH_SLOTS; w++) {
                if (S.s[w].used && &S.s[w] != k && S.s[w].p[0].kbd && S.s[w].p[0].held && !S.s[w].p[0].armed) { e16_held_seen = 1; }
            }
            if (e16_held_seen) { e16_phase = 2; tdrain = ms + 30u; }
        }
    } else if (e16_phase == 2 && ms >= tdrain) {
        drain_on = 1;
        { static const uint8_t b[8] = { 0, 0, 0x05, 0, 0, 0, 0, 0 }; fk_report(1, 1, b, 8); }
        e16_phase = 3;
    }
}
static void scn_e16_hold(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } }; char got[1u << 15];
    base(&sc); sc.ndev = 2; sc.dev[1] = (fu_devspec_t){ DK_KBD, 0, 2, 3000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; sc.run_ms = 8000;
    e16_phase = e16_held_seen = e16_i = 0; per_step = e16_step; run(&sc, st, 0); wire_checks();
    CHK(e16_held_seen, "the second keyboard's first arm was not held while the ring was full");
    CHK(KB(KB_MOUNT) == 2 && KB(KB_HOLD) >= 2u, "mount %u hold %u", KB(KB_MOUNT), KB(KB_HOLD));
    CHK(KB(KB_DROP) == 0, "drop %u", KB(KB_DROP));
    frames(got, sizeof got);
    CHK(strstr(got, " M35") != NULL, "the second keyboard's key never arrived after the hold");
    CHK(count("[USBH] gone") == 0, "a device was removed");
}

/* ---- F7 with two keyboard interfaces: a drop, then the bridge's gap; F15 spurious edges; F30 the resync ------------------------------------------------------------------- */
static int dk_phase, dk_n;
static uint64_t dk_t;
static void dk_step(uint64_t ms)
{
    uint8_t r[8];
    static const uint8_t setup[8] = { 0x66, 0, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09 };
    static const uint8_t wA[8] = { 0x89, 0, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F };
    if (dk_phase == 0 && !kbd_ready()) return;
    switch (dk_phase) {
    case 0: dk_phase = 1; drain_on = 0; break;
    case 1:                                               /* fill with a down / up of 'a' until about 200 bytes are free */
        if (fk_pending(0, 1) == 0 && fk_pending(0, 2) == 0) {
            if (room() > 200u || (dk_n & 1)) {
                memset(r, 0, 8); r[2] = (dk_n & 1) ? 0 : 0x04; fk_report(0, 1, r, 8); dk_n++;
            } else {
                dk_phase = 2;
            }
        }
        break;
    case 2:                                               /* the unit's state, 50 bytes */
        fk_report(0, 1, setup, 8); dk_phase = 3; dk_t = ms; break;
    case 3:
        if (fk_pending(0, 1) == 0 && ms >= dk_t + 5u) {
            static const uint8_t wB[8] = { 0x66, 0, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09 };
            fk_report(0, 1, wA, 8);                       /* interface 0: the worst report (100 bytes, fits) */
            fk_report(0, 2, wB, 8);                       /* interface 1: 19 frames behind it: dropped */
            dk_phase = 4; dk_t = ms;
        }
        break;
    case 4:
        if (ms >= dk_t + 40u) {
            CHK(KB(KB_DROP) == 19u, "drop %u (the second interface's 19 frames, whole)", KB(KB_DROP));
            CHK(KB(KB_HOLD) >= 1u, "no hold before the drop (hold %u)", KB(KB_HOLD));
            drain_on = 1; dk_phase = 5; dk_t = ms;
        }
        break;
    case 5:
        if (ms >= dk_t + 40u) { fk_report(0, 1, setup, 8); dk_phase = 6; }   /* the resync: the unit forgot its previous report */
        break;
    }
}
static void scn_two_drop(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } }; int held_ok = 1; uint8_t want[] = { 0x60, 0x64, 0x61, 0x65, 0x20, 0x35, 0x33, 0x22, 0x12, 0x23 }; unsigned i, c;
    base(&sc); sc.dev[0].kind = DK_KBD2; sc.run_ms = 6000; dk_phase = dk_n = 0; per_step = dk_step; run(&sc, st, 0); wire_checks();
    CHK(dk_phase == 6, "script reached phase %d", dk_phase);
    CHK(KB(KB_MOUNT) == 2 && KB(KB_DROP) == 19u, "mount %u drop %u", KB(KB_MOUNT), KB(KB_DROP));
    CHK(br.seq_gaps == 1u, "bridge seq gaps %u (want 1)", br.seq_gaps);
    for (c = 0; c < 128; c++) {
        int should = 0;
        for (i = 0; i < sizeof want; i++) should |= want[i] == c;
        if (((br.held[c / 8] >> (c % 8)) & 1u) != (unsigned)should) held_ok = 0;
    }
    CHK(held_ok, "the bridge's held set after the resync is not the report's (modifiers and a-f): the guest's view must match the keyboard's");
    CHK(KB(KB_REP) >= 4u, "rep %u", KB(KB_REP));
}

/* ---- F15: two keyboard interfaces share one unit: one STATUS pair, spurious edges ---------------------------------------------------------------------------------------- */
static void scn_two_ifs(void)
{
    fu_scenario_t sc;
    step_t st[] = { REP(0, 0, 1, 0, 0x04, 0, 0, 0, 0, 0), REP(5, 0, 2, 0, 0, 0, 0, 0, 0, 0), UNPLUG(40, 0) };
    base(&sc); sc.dev[0].kind = DK_KBD2; sc.run_ms = 6000; run(&sc, st, NSTEP(st)); wire_checks();
    check_frames("S1 M20 B20 S0");
    CHK(KB(KB_MOUNT) == 2 && KB(KB_UNMOUNT) == 2, "mount %u unmount %u", KB(KB_MOUNT), KB(KB_UNMOUNT));
    CHK(KB(KB_IDLE_OK) == 2 && KB(KB_PROT_OK) == 2, "idle %u prot %u (one per interface)", KB(KB_IDLE_OK), KB(KB_PROT_OK));
    CHK(nreqs(RQ_IDLE) == 2 && nth(RQ_IDLE, 0)->wi == 0u && nth(RQ_IDLE, 1)->wi == 1u, "SET_IDLE per interface");
    CHK(nreqs(RQ_PROT) == 2 && nth(RQ_PROT, 0)->wi == 0u && nth(RQ_PROT, 1)->wi == 1u, "SET_PROTOCOL per interface");
    CHK(nreqs(RQ_REPT) == 2, "LED per mounted interface: %d", nreqs(RQ_REPT));
}

/* ---- Gate 3 mutants M13b (mutate_usbkbd.sh): the coalescing at the mount. A second device's interface 0 is a keyboard pipe (kbd = 1) and unmounted while its interface 1's E17/E18 run;
 * a Caps edge of the first keyboard in that window queues an LED job for that pipe (usbh_kbd_led_push reaches every kbd pipe); the mount that follows finds it queued and queues none: one
 * SET_REPORT per interface for the second device (mount-time job == the coalesced one), not two for interface 0. KB-8.2 ---------------------------------------------------------------- */
static int ld_done;
static void ld_step(uint64_t ms)
{
    uint32_t w, k, n = 0u;
    static const uint8_t caps[8] = { 0, 0, 0x39, 0, 0, 0, 0, 0 };
    (void)ms;
    if (ld_done || KB(KB_MOUNT) < 1u) {
        return;
    }
    for (w = 0u; w < USBH_SLOTS; w++) {
        for (k = 0u; k < USBH_PIPES; k++) {
            n += (S.s[w].used && S.s[w].p[k].kbd) ? 1u : 0u;
        }
    }
    if (n >= 2u && KB(KB_MOUNT) == 1u) {                       /* the second device's interface 0 is kbd and not yet mounted */
        ld_done = 1;
        fk_report(0, 1, caps, 8);
    }
}
static void scn_led_mount_coalesce(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); sc.ndev = 2; sc.dev[1] = (fu_devspec_t){ DK_KBD2, 0, 2, 1500, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 }; sc.run_ms = 8000;
    ld_done = 0; per_step = ld_step; run(&sc, st, 0); wire_checks();
    CHK(ld_done, "the window (a kbd pipe not yet mounted while the first keyboard reports) never opened");
    CHK(KB(KB_MOUNT) == 3u, "mount %u", KB(KB_MOUNT));
    /* dev0: mount LED + caps LED; dev1: interface 0's (queued by the edge, kept by the mount), interface 1's: 4 in all, never 5 */
    CHK(nreqs(RQ_REPT) == 4, "SET_REPORT count %d (4: the mount's job was coalesced into the one the Caps edge queued)", nreqs(RQ_REPT));
}

/* ---- Gate 3 mutant M45: a device in the dropped list (the list is seeded: the fake cannot make the drop itself happen for a keyboard kind) is no keyboard: no E17, no E18, no mount (KB-7.1: "not dropped") -------------------------------------------- */
static int dd_done;
static void dd_step(uint64_t ms)
{
    if (!dd_done && ms >= 100u) {                              /* before the device attaches (t = 300 ms) */
        dd_done = 1;
        S.dropped[0] = 0x12090001u;                            /* the fake keyboard's vid:pid */
        S.ndrop = 1u;
    }
}
static void scn_dropped_not_kbd(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); sc.run_ms = 5000;
    dd_done = 0; per_step = dd_step; run(&sc, st, 0);
    CHK(dd_done, "the dropped list was never seeded");
    CHK(has("skip"), "no HID skip logged: the seeded device was not treated as dropped");
    CHK(KB(KB_MOUNT) == 0u && nreqs(RQ_IDLE) == 0 && nreqs(RQ_PROT) == 0, "mount %u idle %d prot %d (a dropped device is never a keyboard)", KB(KB_MOUNT), nreqs(RQ_IDLE), nreqs(RQ_PROT));
}

/* ---- KB-9.7 / KB-6.9 (3): a halted keyboard endpoint is reset and re-armed; the unit keeps its state ------------------------------------------------------------------- */
static void scn_epreset(void)
{
    fu_scenario_t sc;
    step_t st[] = { REP(0, 0, 1, 0, 0x04, 0, 0, 0, 0, 0), FN(30, arm_errors), REP(300, 0, 1, 0, 0, 0, 0, 0, 0, 0) };
    base(&sc); sc.int_err_kind = DK_KBD; sc.int_err_n = 1; sc.int_err_ms = 0; sc.run_ms = 6000; run(&sc, st, NSTEP(st)); wire_checks();
    check_frames("S1 M20 B20");
    CHK(has("act=reset"), "no pipe reset");
    CHK(KB(KB_UNMOUNT) == 0 && KB(KB_HOLD) == 0, "unmount %u hold %u", KB(KB_UNMOUNT), KB(KB_HOLD));
    CHK(kslot() != NULL && kslot()->p[0].armed, "not re-armed after the reset");
}

/* ---- K8's table: tagging fakes: each unit's indirect site reaches only its own callback ---------------------------------------------------------------------------------------- */
static int tg_key, tg_host, tg_emit, tg_tx, tg_ctx_ok;
static uint8_t tg_code, tg_hfn, tg_etype, tg_earg;
static int tg_which;
static void t_key(void *ctx, uint8_t code, bool down) { (void)down; tg_key++; tg_code = code; if (ctx == &S.kb) tg_ctx_ok++; }
static void t_host(void *ctx, uint8_t fn, bool down) { (void)down; tg_host++; tg_hfn = fn; if (ctx == &S.kb) tg_ctx_ok++; }
static void t_emit(void *ctx, am_kbd_out_t out) { tg_emit++; tg_etype = out.type; tg_earg = out.arg; if (ctx == &S.kb) tg_ctx_ok++; }
static void t_tx(void *ctx, uint8_t b) { (void)b; tg_tx++; if (ctx == &S.kb) tg_ctx_ok++; }
static void tag_install(void)
{
    switch (tg_which) {
    case 0: S.kb.key_fn = t_key; break;
    case 1: S.kb.hostsink.on_host = t_host; break;
    case 2: S.kb.mcu.emit = t_emit; break;
    case 3: S.kb.pk.tx = t_tx; break;
    }
}
static void tag_case(int which)
{
    fu_scenario_t sc;
    step_t st[] = { FN(0, tag_install), REP(0, 0, 1, 0, 0x04, 0, 0, 0, 0, 0), REP(3, 0, 1, 0, 0x45, 0, 0, 0, 0, 0), REP(6, 0, 1, 0, 0, 0, 0, 0, 0, 0) };
    base(&sc); tg_which = which; tg_key = tg_host = tg_emit = tg_tx = tg_ctx_ok = 0; run(&sc, st, NSTEP(st)); finish_drain();
    CHK(fu_violations()[0] == '\0', "violations");
    switch (which) {
    case 0:   /* the report unit's key site: only the key callback; the host site and the MCU's emit and the packetizer untouched */
        CHK(tg_key == 2 && tg_code == 0x20 && tg_host == 0 && tg_emit == 0 && tg_tx == 0, "key site: key %d host %d emit %d tx %d", tg_key, tg_host, tg_emit, tg_tx);
        check_frames("S1 H10");
        break;
    case 1:   /* the host site: only the host callback (a press and a release are both offered by the unit; the glue's own callback is replaced) */
        CHK(tg_host == 2 && tg_hfn == AM_PKT_HOST_MENU && tg_key == 0 && tg_emit == 0, "host site: host %d key %d emit %d", tg_host, tg_key, tg_emit);
        check_frames("S1 M20 B20");
        break;
    case 2:   /* the MCU's emit site: only the emit callback; the packetizer not reached */
        CHK(tg_emit == 3 && tg_key == 0 && tg_host == 0 && tg_tx == 0, "emit site: emit %d key %d host %d tx %d", tg_emit, tg_key, tg_host, tg_tx);
        check_frames("S1");
        break;
    case 3:   /* the packetizer's tx site: only the tx callback (three frames, 15 bytes); nothing staged */
        CHK(tg_tx == 15 && tg_key == 0 && tg_host == 0 && tg_emit == 0, "tx site: tx %d key %d host %d emit %d", tg_tx, tg_key, tg_host, tg_emit);
        check_frames("S1");
        CHK(S.kb.stage_n == 0u, "stage written through a replaced tx");
        break;
    }
    CHK(tg_ctx_ok == tg_key + tg_host + tg_emit + tg_tx, "a callback was given a context other than the glue's");
}
static void scn_tag_key(void) { tag_case(0); }
static void scn_tag_host(void) { tag_case(1); }
static void scn_tag_emit(void) { tag_case(2); }
static void scn_tag_tx(void) { tag_case(3); }
static void init_ptrs(uint64_t ms)
{
    (void)ms;
    if (S.kb.enabled && S.kb.key_fn != NULL) {
        CHK(S.kb.key_fn != NULL && S.kb.hostsink.on_host != NULL && S.kb.mcu.emit != NULL && S.kb.pk.tx != NULL, "a callback pointer unset after init");
        CHK((void *)S.kb.key_fn != (void *)S.kb.hostsink.on_host && (void *)S.kb.mcu.emit != (void *)S.kb.pk.tx && (void *)S.kb.key_fn != (void *)S.kb.mcu.emit
            && (void *)S.kb.hostsink.on_host != (void *)S.kb.pk.tx, "two of the four callbacks are one function");
        CHK(S.kb.hostsink.map == fk_cells()->kbt.hostmap, "host sink map is not kbt.hostmap");
        per_step = NULL;
    }
}
static void scn_ptrs(void)
{
    fu_scenario_t sc; step_t st[1] = { { 0 } };
    base(&sc); sc.run_ms = 1500; per_step = init_ptrs; run(&sc, st, 0);
    CHK(per_step == NULL, "init never completed");
}

typedef struct { const char *name; const char *rows; void (*fn)(void); } scn_t;
static const scn_t SCN[] = {
    { "seq", "F-seq E17-E18-E16-mount-LED, F22 literals", scn_seq },
    { "no_kbd", "F1", scn_no_kbd },
    { "idle_stall", "F2", scn_idle_stall },
    { "prot_stall", "F3", scn_prot_stall },
    { "idle_timeout", "F4 E17 timeout", scn_idle_timeout },
    { "idle_err", "F4 E17 error", scn_idle_err },
    { "prot_timeout", "F4 E18 abandon", scn_prot_timeout },
    { "wrong_len", "F5", scn_wrong_len },
    { "rollover", "F6", scn_rollover },
    { "first_report", "F16", scn_first_report },
    { "f12", "F19", scn_f12 },
    { "caps", "F17", scn_caps },
    { "caps_inflight", "F17 coalesced", scn_caps_inflight },
    { "caps_inflight_on", "F17 in flight", scn_caps_inflight_on },
    { "caps_replug", "F17 LED at mount, KB-8.4", scn_caps_replug },
    { "reset_combo", "F18, KB-11.5", scn_reset_combo },
    { "unplug_held", "F11", scn_unplug_held },
    { "unplug_setreport", "F12", scn_unplug_setreport },
    { "purge", "F12 purge, KB-8.6", scn_purge },
    { "disarm", "KB-9.3", scn_disarm },
    { "dead", "F10, KB-9.5 M2 (DEAD by guard: no publication after)", scn_dead },
    { "dead_hse", "F10 (DEAD by HSE)", scn_dead_hse },
    { "worst", "KB-6.7", scn_worst },
    { "stage_guard", "KB-6.5", scn_stage_guard },
    { "dead_discards_overrun", "KB-6.5, KB-9.5", scn_dead_discards_overrun },
    { "magic_wrong", "F28", scn_magic_wrong },
    { "magic_zero", "F28", scn_magic_zero },
    { "led_stall_data", "F13, F40", scn_led_stall_data },
    { "led_stall_status", "F13, F40", scn_led_stall_status },
    { "led_timeout_data", "F40", scn_led_timeout_data },
    { "led_timeout_status", "F40", scn_led_timeout_status },
    { "in_op_unchanged", "F40 IN op", scn_in_op_unchanged },
    { "hold_resume", "F7, F29", scn_hold_resume },
    { "e16_hold", "KB-6.9 (1)", scn_e16_hold },
    { "two_drop", "F7, F30", scn_two_drop },
    { "two_ifs", "F15", scn_two_ifs },
    { "epreset", "KB-9.7", scn_epreset },
    { "led_mount_coalesce", "KB-8.2, mutant M13b", scn_led_mount_coalesce },
    { "dropped_not_kbd", "KB-7.1, mutant M45", scn_dropped_not_kbd },
    { "tag_key", "K8", scn_tag_key },
    { "tag_host", "K8", scn_tag_host },
    { "tag_emit", "K8", scn_tag_emit },
    { "tag_tx", "K8", scn_tag_tx },
    { "ptrs", "K3", scn_ptrs },
    { NULL, NULL, NULL }
};
