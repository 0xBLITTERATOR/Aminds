#!/usr/bin/env bash
#
# mutate_usbkbd.sh - R0573 Gate 3, KB-14.2 / AT-6: THE MUTANTS OF THE NEW CODE (usb_kbd.c, the keyboard's lines of usb_enum.c, usb_xhci.c, usb_worker.c, kbd_input.c, usb_boot.c, main.c),
# in the form of R0568's mutate_usbh.sh and R0572's mutate_r0572.sh: each mutant is ONE anchored edit (or one small set of them) of a SCRATCH COPY of the committed tree (git archive HEAD,
# extracted outside every work tree; R0573's own tests/ directory of the working tree is overlaid on it so a strengthened test is the one that runs; the root CMakeLists.txt and src/
# of the repository are never touched). Every edit must match EXACTLY as counted, else the run exits 3 (a VACUOUS mutant); a mutant whose build fails is vacuous too.
# Killers (a mutant is KILLED iff at least one of them fails; the first failing one is named, all are listed):
#   host: check_kbd_capture_order.sh (KB-13.3, the source rows of main.c and usb_boot.c) and the r0573 tests built in a scratch cmake build of the scratch tree and run through ctest: r0573_enc (test_usbk_encode), r0573_cells, r0573_cells_core0, r0573_wire,
#         r0573_wire_filter, r0573_preinit_a and r0573_preinit_b (Gate 3b, N-8), r0573_kbd (r0573_test_usbk_glue), and the OFF compiles r0573_cells_off, r0573_wire_off;
#   elf:  the candidate image (AMINDS_USB_HOST=ON, AMINDS_USB_KBD=ON) built incrementally in one reused scratch build directory, then tests/check_usb_worker.sh (U1-U12, K1-K8, X1-X3),
#         check_kbd_names.sh (N1, N2) and check_kbd_drain.sh (D1-D5, with the three OFF reference ELFs of build_off_refs_r0573.sh).
# ARGUED SURVIVORS (equivalent in every reachable state; the argument is in docs/gate3/mutants_run1.txt and the final report): M22c, M25, M26, M34, M38, M39, M52, M53, M57, M70.
# First every killer runs on the UNMUTATED scratch tree and must pass. A survivor is a FAIL of this script (it is argued in docs/gate3, or a test is strengthened and the mutant re-run).
# Usage: bash mutate_usbkbd.sh <repo-root> [label ...]        (a subset by label; default all)
#   R0573_MUT_DIR   scratch directory (default /home/francesco/aminds-build/r0573-mut; it must lie outside <repo-root>)
#   R0573_OFF_DIR   the OFF reference images (default /home/francesco/aminds-build/r0573-off; off-base, off-cand, off-cand-usbhost)
#   MUT_PLANT_ONLY=1  plants each mutant and resets, running no killer (a check that every anchor still applies exactly once)
#   MUT_NO_ELF=1      host killers only
# exit 0 iff every mutant is killed; 1 on a survivor; 2 on a setup failure; 3 on a vacuous mutant.
set -u
export LC_ALL=C
SRC="$(cd "${1:?usage: mutate_usbkbd.sh <repo-root> [label ...]}" && pwd)"; shift
ONLY="$*"
W="${R0573_MUT_DIR:-/home/francesco/aminds-build/r0573-mut}"
case "${W}" in "${SRC}"/*) echo "[FAIL] the scratch directory is inside the tree"; exit 2;; esac
mkdir -p "${W}"; export TMPDIR="${W}/tmp"; mkdir -p "${TMPDIR}"
TREE="${W}/tree"
[ -e "${TREE}" ] && rm -r "${TREE}"
mkdir -p "${TREE}"
(cd "${SRC}" && git archive HEAD | tar -x -C "${TREE}") || exit 2
# the working tree's R0573 tests (a strengthened test is not committed yet): overlaid on the committed tree
cp -a "${SRC}/releases/R0573_USB_Keyboard/tests/." "${TREE}/releases/R0573_USB_Keyboard/tests/" || exit 2
echo "=== mutate_usbkbd.sh: scratch tree ${TREE} ($(cd "${SRC}" && git rev-parse --short HEAD) + R0573's tests/ of the working tree), host build ${W}/hb, image build ${W}/eb ==="
export R0573_TREE="${TREE}" R0573_W="${W}" R0573_ONLY="${ONLY}" R0573_OFF="${R0573_OFF_DIR:-/home/francesco/aminds-build/r0573-off}"
exec python3 -I -B - <<'PY'
import os, subprocess, sys
T = os.environ["R0573_TREE"]; W = os.environ["R0573_W"]; ONLY = os.environ.get("R0573_ONLY", "").split(); OFF = os.environ["R0573_OFF"]
PLANT = os.environ.get("MUT_PLANT_ONLY") == "1"; NOELF = os.environ.get("MUT_NO_ELF") == "1"
HB = os.path.join(W, "hb"); EB = os.path.join(W, "eb")
TC = os.path.expanduser("~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin")
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image: the scratch configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable is deleted.]
env = dict(os.environ); env["PATH"] = TC + ":" + env["PATH"]; env["SOURCE_DATE_EPOCH"] = "1795003200"
HOST = "releases/R0573_USB_Keyboard/tests/host"
def sh(cmd, timeout=3000):
    try:
        r = subprocess.run(cmd, shell=True, capture_output=True, text=True, env=env, timeout=timeout)
        return r.returncode, (r.stdout + r.stderr)
    except subprocess.TimeoutExpired:
        return 124, "timeout"
def rd(p): return open(os.path.join(T, p), encoding="utf-8", errors="surrogateescape").read()
def wr(p, t): open(os.path.join(T, p), "w", encoding="utf-8", errors="surrogateescape").write(t)
def once(p, old, new):
    t = rd(p); n = t.count(old)
    if n != 1: return "VACUOUS (%d matches of %r in %s)" % (n, old[:60], p)
    wr(p, t.replace(old, new)); return None
def edits(*e):
    def f():
        for x in e:
            r = once(*x)
            if r: return r
        return None
    return f

D = "src/hal/rpi4/"
KB, EN, XH, WK, UB, MA, KI = D + "usb_kbd.c", D + "usb_enum.c", D + "usb_xhci.c", D + "usb_worker.c", D + "usb_boot.c", D + "main.c", D + "kbd_input.c"
FILES = (KB, EN, XH, WK, UB, MA, KI)

# the killers -------------------------------------------------------------------------------------------------------------------------------------------
HOSTT = ["r0573_enc", "r0573_cells", "r0573_cells_core0", "r0573_wire", "r0573_wire_filter", "r0573_kbd", "r0573_cells_off", "r0573_wire_off", "r0573_preinit_a", "r0573_preinit_b"]
TARGETS = "test_usbk_encode test_usbk_cells test_usbk_cells_off test_usbk_boot test_usbk_wire test_usbk_wire_off test_usbk_filter test_usbk_preinit r0573_test_usbk_glue"
def k_host():
    rc, o = sh("nice -n 19 cmake --build %s -j2 --target %s > %s/hb.log 2>&1" % (HB, TARGETS, W))
    if rc: return None, ["BUILD"]
    dead = []
    for t in HOSTT:
        rc, o = sh("cd %s && nice -n 19 ctest -R '^%s$' --timeout 600 > %s/ct.log 2>&1" % (HB, t, W))
        if rc: dead.append(t)
    rc, o = sh("bash %s/%s/check_kbd_capture_order.sh %s" % (T, HOST, T))          # main.c is not compiled by a host test: the capture order is read in the source
    if rc: dead.append("check_kbd_capture_order")
    return True, dead
def k_elf():
    rc, o = sh("nice -n 19 cmake --build %s -j2 > %s/eb.log 2>&1" % (EB, W))
    if rc: return None, ["BUILD"]
    elf = EB + "/aminds_rpi4_boot.elf"; bd = EB + "/CMakeFiles/aminds_rpi4_boot.dir"; dead = []
    def rows(name, cmd):
        rc, o = sh(cmd)
        if rc == 0: return
        fl = [l.split()[1] for l in o.split("\n") if l.strip().startswith("[FAIL]") and len(l.split()) > 1]
        dead.append("%s %s" % (name, "/".join(fl) if fl else "exit %d" % rc))
    rows("check_usb_worker", "bash %s/tests/check_usb_worker.sh --objs %s %s" % (T, bd, elf))
    rows("check_kbd_names", "bash %s/%s/check_kbd_names.sh --bdir %s %s" % (T, HOST, bd, elf))
    rows("check_kbd_drain", "bash %s/%s/check_kbd_drain.sh --off %s/off-base/aminds_rpi4_boot.elf --off %s/off-cand/aminds_rpi4_boot.elf --off %s/off-cand-usbhost/aminds_rpi4_boot.elf %s" % (T, HOST, OFF, OFF, OFF, elf))
    return True, dead

# the mutants (label, what, edit, expected killer family) --------------------------------------------------------------------------------------------------
PUBLISH_OLD = ("        for (i = 0u; i < n; i++) {\n            c->kbw.data[(wr + i) & (USB_KBW_N - 1u)] = K.stage[i];\n        }\n"
               "        __atomic_store_n(&c->kbw.wr, wr + n, __ATOMIC_RELEASE);\n")
PUBLISH_NEW = ("        __atomic_store_n(&c->kbw.wr, wr + n, __ATOMIC_RELEASE);\n"
               "        for (i = 0u; i < n; i++) {\n            c->kbw.data[(wr + i) & (USB_KBW_N - 1u)] = K.stage[i];\n        }\n")
POLL_OLD = ("    for (i = 0u; i < n; i++) {\n        am_input_bridge_byte(&g_bridge, g_usb_cells.kbw.data[(r + i) & (USB_KBW_N - 1u)]);\n    }\n"
            "    if (n != 0u) {\n        __atomic_store_n(&g_usb_cells.kbr.rd, r + n, __ATOMIC_RELEASE);\n        g_wire_rd += n;\n    }\n")
POLL_NEW = ("    if (n != 0u) {\n        __atomic_store_n(&g_usb_cells.kbr.rd, r + n, __ATOMIC_RELEASE);\n        g_wire_rd += n;\n    }\n"
            "    for (i = 0u; i < n; i++) {\n        am_input_bridge_byte(&g_bridge, g_usb_cells.kbw.data[(r + i) & (USB_KBW_N - 1u)]);\n    }\n")
TABLES = ("    am_keymap_build(g_usb_cells.kbt.keymap, AM_KEYMAP_ISO);       /* the RP2040's form factor constant (firmware/rp2040/src/main.c:74) */\n"
          "    am_hostmap_build(g_usb_cells.kbt.hostmap);\n    g_usb_cells.kbt.form = (uint32_t)AM_KEYMAP_ISO;\n")
MAGIC = "    __atomic_store_n(&g_usb_cells.kbt.magic, USB_KBT_MAGIC, __ATOMIC_RELEASE);\n"
START = "    __atomic_store_n(&g_usb_cells.ctl.start, 1u, __ATOMIC_RELEASE);\n    ln_begin(\"boot start=1\");"
CAP = "    usb0_kb_capture();\n    wire_rd_cap = kbd_input_wire_rd();\n    kb_cap = *kbd_input_bridge();\n"
K3_OLD = "    K.key_fn = usbh_kbd_cb_key;\n"
K3_FN = ("static void kb_other_key(void *ctx, uint8_t code, bool down)\n{\n    (void)ctx;\n    am_kbd_mcu_key(&K.mcu, code, down);\n}\n\n"
         "/* KB-4.5, KB-6.2: called once by core 3")

M = [
 # ---- KB-14.2's list ----
 ("M01", "stlr of wr before the data stores", edits((KB, PUBLISH_OLD, PUBLISH_NEW)), "host/elf"),
 ("M02", "rd stored before the bytes are read (kbd_input_poll)", edits((KI, POLL_OLD, POLL_NEW)), "host"),
 ("M03", "the 16-byte bound removed (kbd_input.c)", edits((KI, "    if (n > 16u) {\n        n = 16u;\n    }\n", "")), "host"),
 ("M04a", "re-arm before the copy (usb_enum.c: arm, then usbh_kbd_report)", edits((EN, "                usbh_kbd_report(ws, pi, p->len);         /* KB-6.4: after the count, length and civac, BEFORE the re-arm (copy, then re-arm) */\n",
         "                usbh_pipe_arm(ws, pi);\n                usbh_kbd_report(ws, pi, p->len);\n")), "host"),
 ("M04b", "re-arm before the copy (usb_kbd.c: arm at the head of the copy)", edits((KB, "    for (i = 0u; i < AM_HID_REPORT_LEN; i++) {                        /* copy, THEN re-arm", "    usbh_pipe_arm(ws, pi);\n    for (i = 0u; i < AM_HID_REPORT_LEN; i++) {                        /* copy, THEN re-arm")), "host"),
 ("M05", "the civac of the report buffer removed (F21)", edits((EN, "        usbh_hw_civac(usbh_pg(usbh_spg(ws, USBH_SPG_BUF)) + USBH_BUF_RING(pi) / 4u, p->mps);\n", "")), "host"),
 ("M06a", "the room test removed in usbh_kbd_arm_ok (arm always)", edits((KB, "    if (usbh_kbd_room() >= KB_WORST_BYTES) {\n        p->held = 0u;", "    if (1) {\n        p->held = 0u;")), "host"),
 ("M06b", "the room test removed in usbh_kbd_hold_poll", edits((KB, "p[k].held && usbh_kbd_room() >= KB_WORST_BYTES) {", "p[k].held) {")), "host"),
 ("M07", "the drop's am_hid_report_init removed", edits((KB, "        K.kb[KB_DROP] += K.stage_fr;\n        am_hid_report_init(&K.rep);\n", "        K.kb[KB_DROP] += K.stage_fr;\n")), "host"),
 ("M08", "SET_PROTOCOL after the arm (the pipe armed before E17/E18)", edits((EN, "            C.phase = EN_E17;\n", "            usbh_pipe_arm(ws, C.bit);\n            C.phase = EN_E17;\n")), "host"),
 ("M09", "TRT 3 (IN) for the OUT request (usbh_trb_setup_out)", edits((XH, "(wlen != 0u ? TRB_TRT_OUT : TRB_TRT_NONE)", "(wlen != 0u ? TRB_TRT_IN : TRB_TRT_NONE)")), "host"),
 ("M10", "DIR IN on the data stage (usbh_trb_data_imm)", edits((XH, "    t[3] = (cyc & 1u) | TRB_IDT | T_DATA << TRB_TYPE_SHIFT;\n", "    t[3] = (cyc & 1u) | TRB_IDT | T_DATA << TRB_TYPE_SHIFT | TRB_DIR_IN;\n")), "host"),
 ("M11a", "IDT cleared on the data stage", edits((XH, "    t[3] = (cyc & 1u) | TRB_IDT | T_DATA << TRB_TYPE_SHIFT;\n", "    t[3] = (cyc & 1u) | T_DATA << TRB_TYPE_SHIFT;\n")), "host"),
 ("M11b", "IDT cleared on the OUT setup stage", edits((XH, "(cyc & 1u) | TRB_IDT | T_SETUP << TRB_TYPE_SHIFT | (wlen != 0u ? TRB_TRT_OUT", "(cyc & 1u) | T_SETUP << TRB_TYPE_SHIFT | (wlen != 0u ? TRB_TRT_OUT")), "host"),
 ("M12", "the LED byte inverted (usbh_kbd_led_byte)", edits((KB, "return K.led_want ? 0x02u : 0x00u;", "return K.led_want ? 0x00u : 0x02u;")), "host"),
 ("M13a", "coalescing removed: usbh_kbd_led_push queues without the queued test", edits((KB, "if (S.s[w].p[k].kbd && !usbh_job_queued(J_KBDLED, w, k)) {", "if (S.s[w].p[k].kbd) {")), "host"),
 ("M13b", "coalescing removed: usbh_kbd_mount queues without the queued test", edits((KB, "    if (!usbh_job_queued(J_KBDLED, ws, pi)) {\n        usbh_job_push(J_KBDLED, ws, pi, 0u);\n    }\n    usbh_kbd_finish();", "    usbh_job_push(J_KBDLED, ws, pi, 0u);\n    usbh_kbd_finish();")), "host"),
 ("M14a", "unmount not called on disarm (usbh_epreset_run)", edits((EN, "                usbh_kbd_unmount(ws, C.pref & 1u);       /* KB-9.3: the keyboard is, from then on, functionally gone */\n", "")), "host"),
 ("M14b", "unmount not called on the slot's free (usbh_ws_free)", edits((EN, "                usbh_kbd_unmount(ws, kp);\n", "")), "host"),
 ("M15", "STATUS detached not published on DEAD (the usbh_kbd_dead call removed from usbh_dead)", edits((WK, "    usbh_kbd_dead();                                  /* KB-9.5: BEFORE the publication, so the one DEAD snapshot holds the unmount frame's counts */\n", "")), "host"),
 ("M16", "the magic test removed (usbh_kbd_init)", edits((KB, "    if (m != USB_KBT_MAGIC) {", "    if (0) {")), "host"),
 ("M17", "a unit callback pointer replaced by a non-glue function (K3)", edits((KB, K3_OLD, "    K.key_fn = kb_other_key;\n    (void)usbh_kbd_cb_key;\n"), (KB, "/* KB-4.5, KB-6.2: called once by core 3", K3_FN)), "elf"),
 ("M18a", "a plain str for the stlr of wr (usbh_kbd_publish)", edits((KB, "__atomic_store_n(&c->kbw.wr, wr + n, __ATOMIC_RELEASE);", "__atomic_store_n(&c->kbw.wr, wr + n, __ATOMIC_RELAXED);")), "elf"),
 ("M18b", "a plain ldr for the ldar of wr (kbd_input_poll)", edits((KI, "uint32_t w = __atomic_load_n(&g_usb_cells.kbw.wr, __ATOMIC_ACQUIRE);", "uint32_t w = __atomic_load_n(&g_usb_cells.kbw.wr, __ATOMIC_RELAXED);")), "elf"),
 ("M18c", "a plain str for the stlr of rd (kbd_input_poll)", edits((KI, "__atomic_store_n(&g_usb_cells.kbr.rd, r + n, __ATOMIC_RELEASE);", "__atomic_store_n(&g_usb_cells.kbr.rd, r + n, __ATOMIC_RELAXED);")), "elf"),
 ("M19a", "fail_dir of the OUT request's data stage as for an IN op (F40)", edits((EN, "(trb_pa == o->data_pa ? (o->dout ? 0u : 1u) :", "(trb_pa == o->data_pa ? 1u :")), "host"),
 ("M19b", "fail_dir of the OUT request's status stage as for an IN op (F40)", edits((EN, "(o->has_data ? o->dout : 1u)", "(o->has_data ? 0u : 1u)")), "host"),
 ("M20", "the stage guard calls usbh_dead from a callback (K1, K8)", edits((KB, "        K.stage_over = 1u;\n        return;\n", "        K.stage_over = 1u;\n        usbh_dead(USBH_WHY_KBD);\n        return;\n")), "elf/host"),
 ("M21a", "E17's failure abandons the device (KB-7.5)", edits((EN, "            S.kb.kb[KB_IDLE_FAIL]++;\n        }\n        C.phase = EN_E18;", "            S.kb.kb[KB_IDLE_FAIL]++;\n            usbh_abandon(17u, o->code, 2u);\n            return;\n        }\n        C.phase = EN_E18;")), "host"),
 ("M21b", "E17's STALL abandons the device (KB-7.5)", edits((EN, "            S.kb.kb[KB_IDLE_STALL]++;                    /* tolerated: logged, not retried */\n", "            S.kb.kb[KB_IDLE_STALL]++;\n            usbh_abandon(17u, o->code, 2u);\n            return;\n")), "host"),
 ("M22a", "usb_boot.c: the tables built AFTER the ctl.start store", edits((UB, TABLES, ""), (UB, START, "    __atomic_store_n(&g_usb_cells.ctl.start, 1u, __ATOMIC_RELEASE);\n" + TABLES + "    ln_begin(\"boot start=1\");")), "host"),
 ("M22b", "usb_boot.c: the magic stored BEFORE the tables", edits((UB, MAGIC, ""), (UB, TABLES, MAGIC + TABLES)), "host"),
 ("M22c", "usb_boot.c: the magic stored plain (no release)", edits((UB, "__atomic_store_n(&g_usb_cells.kbt.magic, USB_KBT_MAGIC, __ATOMIC_RELEASE);", "__atomic_store_n(&g_usb_cells.kbt.magic, USB_KBT_MAGIC, __ATOMIC_RELAXED);")), "host/elf"),
 ("M22d", "usb_boot.c: the form constant AM_KEYMAP_ANSI", edits((UB, "am_keymap_build(g_usb_cells.kbt.keymap, AM_KEYMAP_ISO);", "am_keymap_build(g_usb_cells.kbt.keymap, AM_KEYMAP_ANSI);")), "host"),
 ("M22e", "usb_boot.c: the hostmap not built", edits((UB, "    am_hostmap_build(g_usb_cells.kbt.hostmap);\n", "")), "host"),
 ("M23", "main.c ks_on_status: the capture after the first puts (KB-13.3)", edits((MA, CAP, ""), (MA, "    put_dec((g_audio.max_drain_gap * 1000000u) / freq);\n#ifdef AM_CORES_FLIP\n    fc_status();", "    put_dec((g_audio.max_drain_gap * 1000000u) / freq);\n" + CAP + "#ifdef AM_CORES_FLIP\n    fc_status();")), "host/source"),
 ("M23b", "main.c ks_on_status: wr captured before rd (KB-13.3: rd, then wr)", edits((UB, "    usb0_kb_rd = g_usb_cells.kbr.rd;\n    usb0_kb_wr = __atomic_load_n(&g_usb_cells.kbw.wr, __ATOMIC_ACQUIRE);\n", "    usb0_kb_wr = __atomic_load_n(&g_usb_cells.kbw.wr, __ATOMIC_ACQUIRE);\n    usb0_kb_rd = g_usb_cells.kbr.rd;\n")), "host/source"),
 # ---- places the tests may not watch (found by reading the new code) ----
 ("M24", "usbh_kbd_report: the length test removed", edits((KB, "    if (len != AM_HID_REPORT_LEN) {", "    if (len == 0xFFFFu) {")), "host"),
 ("M25", "usbh_kbd_report: the mount test removed", edits((KB, "    if (!am_hid_mount_has(&K.mnt, (uint8_t)ws, (uint8_t)pi)) {\n        return;\n    }\n    K.kb[KB_REP]++;", "    K.kb[KB_REP]++;")), "host"),
 ("M26", "KB_WORST_BYTES 99 (the room threshold)", edits((KB, "#define KB_WORST_BYTES 100u", "#define KB_WORST_BYTES 99u")), "host"),
 ("M27", "usbh_kbd_publish: n < room (the exact fit dropped)", edits((KB, "    if (n <= room) {", "    if (n < room) {")), "host"),
 ("M28", "usbh_kbd_publish: KB_FR not counted", edits((KB, "        K.kb[KB_FR] += K.stage_fr;\n", "")), "host"),
 ("M29", "usbh_kbd_publish: KB_DROP not counted", edits((KB, "        K.kb[KB_DROP] += K.stage_fr;\n", "")), "host"),
 ("M30", "usbh_kbd_cb_tx: the stage bound > instead of >=", edits((KB, "if (K.stage_n >= (uint32_t)sizeof K.stage) {", "if (K.stage_n > (uint32_t)sizeof K.stage) {")), "host"),
 ("M31", "usbh_kbd_cb_tx: stage_over never set", edits((KB, "        K.stage_over = 1u;\n        return;\n", "        return;\n")), "host"),
 ("M32", "usbh_kbd_dead: the final publish removed", edits((KB, "    usbh_kbd_publish();\n}\n\nstatic uint32_t usbh_kbd_room", "}\n\nstatic uint32_t usbh_kbd_room")), "host"),
 ("M33", "usbh_kbd_report: the LED test (caps change) removed", edits((KB, "    if ((K.mcu.caps_locked ? 1u : 0u) != K.led_want) {", "    if (0) {")), "host"),
 ("M34", "usbh_kbd_mount: led_want not taken from caps_locked", edits((KB, "    K.led_want = K.mcu.caps_locked ? 1u : 0u;\n    if (!usbh_job_queued(J_KBDLED, ws, pi)) {", "    if (!usbh_job_queued(J_KBDLED, ws, pi)) {")), "host"),
 ("M35", "usbh_worker_step: usbh_kbd_hold_poll not called", edits((WK, "        usbh_kbd_hold_poll();\n", "")), "host"),
 ("M36", "usbh_job_purge: J_KBDLED no longer kept", edits((WK, "        if (j->kind == J_KBDLED && j->ws == ws) {\n            continue;\n        }\n", "")), "host"),
 ("M37", "usbh_pipe_event: the DEAD return after usbh_kbd_report removed", edits((EN, "                if (S.phase == USB_ST_DEAD) {\n                    return;                              /* the stage guard", "                if (0) {\n                    return;                              /* the stage guard")), "host"),
 ("M38", "usbh_pipe_event: the CC_MISSED arm without usbh_kbd_arm_ok", edits((EN, "        (void)usbh_kbd_arm_ok(ws, pi);\n#endif\n        usbh_pipe_arm(ws, pi);                           /* counted only, no halt */", "#endif\n        usbh_pipe_arm(ws, pi);                           /* counted only, no halt */")), "host"),
 ("M39", "usbh_epreset_run: the re-arm after a reset without usbh_kbd_arm_ok", edits((EN, "        (void)usbh_kbd_arm_ok(ws, C.pref & 1u);\n#endif\n        usbh_pipe_arm(ws, C.pref & 1u);", "#endif\n        usbh_pipe_arm(ws, C.pref & 1u);")), "host"),
 ("M40", "usbh_pipe_arm: the held guard removed", edits((EN, "    if (p->held) {\n        return;                                          /* KB-6.9", "    if (0) {\n        return;                                          /* KB-6.9")), "host"),
 ("M41", "usbh_enum_e16: the arm without usbh_kbd_arm_ok", edits((EN, "        (void)usbh_kbd_arm_ok(ws, k);\n", "")), "host"),
 ("M42", "usbh_enum_e16: usbh_kbd_mount not called", edits((EN, "            usbh_kbd_mount(ws, k);                       /* KB-6.3: before the first arm, so STATUS attached is the first frame */\n", "            (void)k;\n")), "host"),
 ("M43", "E18: the STALL branch removed (a STALL abandons through the retry path)", edits((EN, "        if (o->code == CC_STALL) {                       /* before usbh_ctl_result_retry", "        if (0) {                                         /* before usbh_ctl_result_retry")), "host"),
 ("M44", "E18: the pipe not marked kbd", edits((EN, "            d->p[C.bit].kbd = 1u;\n", "")), "host"),
 ("M45", "usbh_enum_kbd_next: the dropped-device test removed", edits((EN, " && S.kb.enabled && !usbh_dropped((uint32_t)d->vid << 16 | d->pid)) {", " && S.kb.enabled) {")), "host"),
 ("M46", "usbh_enum_kbd_next: the protocol byte (cls[2] == 1) not tested", edits((EN, "p->cls[2] == 1u && S.kb.enabled", "S.kb.enabled")), "host"),
 ("M47", "J_KBDLED: wValue 0x0100 (Input report) instead of 0x0200 (Output)", edits((EN, "RQ_SET_REPORT, 0x0200u,", "RQ_SET_REPORT, 0x0100u,")), "host"),
 ("M48", "J_KBDLED: KB_LED_LAST not recorded", edits((EN, "        S.kb.kb[KB_LED_LAST] = byte;\n", "")), "host"),
 ("M49", "J_KBDLED: STALL counted as a failure", edits((EN, "S.kb.kb[code == CC_STALL ? KB_LED_STALL : KB_LED_FAIL]++;", "S.kb.kb[code == CC_STALL ? KB_LED_FAIL : KB_LED_STALL]++;")), "host"),
 ("M50", "usbh_ctl_begin_out: dout 0", edits((EN, "    o->dout = 1u;\n", "    o->dout = 0u;\n")), "host"),
 ("M51", "usbh_ctl_begin_out: the status stage's DIR as for an IN request", edits((EN, "    usbh_trb_status(t, 0, 0u);                           /* DIR IN, IOC */", "    usbh_trb_status(t, 1, 0u);")), "host"),
 ("M52", "usbh_ctl_begin_out: wlen kept (the success branch's civac runs)", edits((EN, "    o->wlen = 0u;                                        /* no IN buffer", "    o->wlen = wlen;                                      /* no IN buffer")), "host"),
 ("M53", "usbh_ctl_begin_out: tt_quirk removed", edits((EN, "    o->status_pa = usbh_ring_put(&d->ep0, t, 0, NULL);\n    usbh_ring_commit(&d->ep0, defer);\n    tt_quirk(d);\n", "    o->status_pa = usbh_ring_put(&d->ep0, t, 0, NULL);\n    usbh_ring_commit(&d->ep0, defer);\n")), "host"),
 ("M54", "usbh_trb_data_imm: the Length field 8 instead of len", edits((XH, "    t[2] = len & 0x1FFFFu;\n    t[3] = (cyc & 1u) | TRB_IDT | T_DATA", "    t[2] = 8u;\n    t[3] = (cyc & 1u) | TRB_IDT | T_DATA")), "host"),
 ("M55", "usbh_trb_data_imm: the data byte at bits 15:8", edits((XH, "lo |= (uint32_t)data8[i] << (8u * i);", "lo |= (uint32_t)data8[i] << (8u * i + 8u);")), "host"),
 ("M56", "usbh_kbd_hold_poll: arm before the held flag is cleared", edits((KB, "                S.s[w].p[k].held = 0u;\n                usbh_pipe_arm(w, k);", "                usbh_pipe_arm(w, k);\n                S.s[w].p[k].held = 0u;")), "host"),
 ("M57", "usbh_kbd_arm_ok: the held flag not cleared when room returns", edits((KB, "    if (usbh_kbd_room() >= KB_WORST_BYTES) {\n        p->held = 0u;\n        return 1;", "    if (usbh_kbd_room() >= KB_WORST_BYTES) {\n        return 1;")), "host"),
 ("M58", "usbh_kbd_arm_ok: KB_HOLD not counted", edits((KB, "        K.kb[KB_HOLD]++;\n", "")), "host"),
 ("M59", "usbh_dead: usbh_kbd_dead after the publication", edits((WK, "    usbh_kbd_dead();                                  /* KB-9.5: BEFORE the publication, so the one DEAD snapshot holds the unmount frame's counts */\n#endif\n    usbh_publish();", "#endif\n    usbh_publish();\n    usbh_kbd_dead();")), "host"),
 ("M60", "usbh_kbd_mount: am_kbd_mcu_attached not called", edits((KB, "        am_kbd_mcu_attached(&K.mcu);\n", "")), "host"),
 ("M61", "usbh_kbd_unmount_one: am_kbd_mcu_detached not called", edits((KB, "        am_kbd_mcu_detached(&K.mcu);\n", "")), "host"),
 ("M62", "usbh_kbd_cb_key: KB_EDGE not counted", edits((KB, "    am_kbd_mcu_key(&K.mcu, code, down);\n    K.kb[KB_EDGE]++;\n", "    am_kbd_mcu_key(&K.mcu, code, down);\n")), "host"),
 ("M63", "usbh_kbd_init: the host sink on the keymap table", edits((KB, "K.hostsink.map = S.cells->kbt.hostmap;", "K.hostsink.map = S.cells->kbt.keymap;")), "host"),
 ("M64", "usbh_kbd_report: the feed on the host table", edits((KB, "am_hid_report_feed(&K.rep, rep8, AM_HID_REPORT_LEN, S.cells->kbt.keymap,", "am_hid_report_feed(&K.rep, rep8, AM_HID_REPORT_LEN, S.cells->kbt.hostmap,")), "host"),
 ("M65", "usbh_publish: the kb counters copied one short", edits((WK, "for (i = 0u; i < USB_KB_N; i++) {\n        st->kb[i] = S.kb.kb[i];", "for (i = 0u; i + 1u < USB_KB_N; i++) {\n        st->kb[i] = S.kb.kb[i];")), "host"),
 ("M66", "usb0_read_stat: the kb counters not copied", edits((UB, "            o->kb[i] = st->kb[i];\n", "")), "host"),
 ("M67", "kbd_input_poll: wire_rd counts one per call", edits((KI, "        g_wire_rd += n;\n", "        g_wire_rd++;\n")), "host"),
 ("M68", "kbd_input_poll: the ring index not masked", edits((KI, "g_usb_cells.kbw.data[(r + i) & (USB_KBW_N - 1u)]);", "g_usb_cells.kbw.data[(r + i) % (USB_KBW_N + 1u)]);")), "host"),
 ("M69", "usbh_kbd_publish: the ring index not masked", edits((KB, "c->kbw.data[(wr + i) & (USB_KBW_N - 1u)] = K.stage[i];", "c->kbw.data[(wr + i) % (USB_KBW_N + 1u)] = K.stage[i];")), "host"),
 ("M70", "usbh_kbd_overrun: the report state not reset", edits((KB, "    K.stage_over = 0u;\n    am_hid_report_init(&K.rep);\n    return n;", "    K.stage_over = 0u;\n    return n;")), "host"),
 # ---- Gate 3b (N-8): the init flag of the wire's drain ----
 ("M85", "kbd_input_poll: the init flag not tested (the wire is read before kbd_input_init)", edits((KI, "    if (!g_wire_live) {     /* R0573 Gate 3b (N-8): kbd_input_init has not run: the bytes stay in the ring */\n        n = 0u;\n    }\n", "")), "host"),
 ("M86", "kbd_input_init: the flag never set (the wire is never read)", edits((KI, "    g_wire_live = 1u;\n#endif\n}\n", "#endif\n}\n")), "host"),
 ("M87", "the flag born set (set early: live from the start)", edits((KI, "static uint32_t g_wire_live;\n", "static uint32_t g_wire_live = 1u;\n")), "host"),
 ("M88", "the flag set at the top of kbd_input_init (not last)", edits((KI, "    g_wire_live = 1u;\n#endif\n}\n", "#endif\n}\n"), (KI, "    am_input_port_init(&g_port, model, g_port.ptr);\n", "#ifdef AM_CORES_USB_KBD\n    g_wire_live = 1u;\n#endif\n    am_input_port_init(&g_port, model, g_port.ptr);\n")), "host"),
 ("M89", "the flag test inverted (the wire is read only before the init)", edits((KI, "    if (!g_wire_live) {     /* R0573", "    if (g_wire_live) {     /* R0573")), "host"),
 ("M90", "the flag test lets the first call through (n = 0 only from the second poll: the bound removed from the test)", edits((KI, "    if (!g_wire_live) {     /* R0573 Gate 3b (N-8): kbd_input_init has not run: the bytes stay in the ring */\n        n = 0u;\n", "    if (!g_wire_live && n > 5u) {     /* R0573 Gate 3b (N-8): kbd_input_init has not run: the bytes stay in the ring */\n        n = 0u;\n")), "host"),
]

def run_mutant(label, edit, fam):
    saved = {p: rd(p) for p in FILES}
    r = edit()
    res = None
    if r:
        res = ("VAC", r)
    elif PLANT:
        res = ("PLANTED", "")
    else:
        killers = []
        ok, d = k_host()
        if ok is None: res = ("VAC", "the host build fails (a mutant that does not compile kills nothing)")
        else:
            killers += d
            if not NOELF:
                ok, d = k_elf()
                if ok is None: res = ("VAC", "the image build fails")
                else: killers += d
        if res is None: res = ("KILLED", killers) if killers else ("SURVIVED", "")
    for p, t in saved.items(): wr(p, t)
    return res

def baseline():
    if PLANT: return True
    rc, o = sh("nice -n 19 cmake -S %s -B %s > %s/cfg.log 2>&1" % (T, HB, W))
    if rc: print("[FAIL] the host configure fails"); return False
    ok, d = k_host()
    print("  baseline host   %s" % ("PASS" if ok and not d else "FAIL " + " ".join(d)))
    bad = bool(d) or ok is None
    if not NOELF:
        if not os.path.exists(EB + "/CMakeCache.txt"):
            rc, o = sh("nice -n 19 cmake -B %s -S %s/src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=%s/tools/rpi4-baremetal.toolchain.cmake -DAMINDS_IMAGE_NAME=mut -DAMINDS_KICKSTART_ROM=ON "
                       "-DAMINDS_DISK_IMAGE=spooky_town_fixed.adf -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON > %s/eb.cfg.log 2>&1" % (EB, T, T, W))
            if rc: print("[FAIL] the image configure fails"); return False
        ok, d = k_elf()
        print("  baseline image  %s" % ("PASS" if ok and not d else "FAIL " + " ".join(d)))
        bad = bad or bool(d) or ok is None
    return not bad

if not baseline():
    print("[FAIL] the unmutated scratch tree does not pass: no mutant is run"); sys.exit(2)
n = 0; killed = 0; surv = []; vac = []
for label, what, edit, fam in M:
    if ONLY and label not in ONLY: continue
    n += 1
    st, info = run_mutant(label, edit, fam)
    if st == "VAC": vac.append(label); print("  %-5s VACUOUS  %s: %s" % (label, what, info))
    elif st == "PLANTED": print("  %-5s planted  %s" % (label, what))
    elif st == "KILLED": killed += 1; print("  %-5s KILLED by %s   [%s]" % (label, info[0], what)); print("        all killers: %s" % ", ".join(info))
    else: surv.append(label); print("  %-5s SURVIVED  [%s]" % (label, what))
    sys.stdout.flush()
print("mutants run: %d; killed: %d/%d; survivors: %s; vacuous: %s" % (n, killed, n, surv or "none", vac or "none"))
sys.exit(3 if vac else (1 if surv else 0))
PY
