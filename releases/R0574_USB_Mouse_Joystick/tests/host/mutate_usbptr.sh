#!/usr/bin/env bash
#
# mutate_usbptr.sh - R0574 Gate 3, MJ-13.2 / AT-6 and N-3 (R1-R8): THE MUTANTS OF THE NEW CODE (usb_ptr.c, the pointing lines of usb_kbd.c, usb_enum.c, usb_worker.c, usb_boot.c), in the form of
# R0573's mutate_usbkbd.sh: each mutant is ONE anchored edit (or a small set) of a SCRATCH COPY of the committed tree (git archive HEAD, extracted outside every work tree; R0574's and R0573's tests/ of
# the working tree are overlaid on it so a strengthened test is the one that runs; the repository is never touched). Every edit must match EXACTLY once, else the run exits 3 (VACUOUS); a mutant whose
# build fails is vacuous too. Killers: the host tests built in a scratch cmake build of the scratch tree and run through ctest: r0574_padrep, r0574_mouse, r0574_ptt, r0574_named, r0574_wire,
# r0574_cells, r0574_ptr, r0574_ptr_tags, r0574_kbd_r (R0573's T-KBD re-run on the candidate), r0574_cells_r (R0573's T-CELLS re-run), and check_kbd_capture_order.sh (the source rows of main.c and
# usb_boot.c). The ELF family (mutants whose rule is K1-K9 of check_usb_worker.sh) runs only with MUT_ELF=1 and the candidate image configured; without it those mutants are reported ELF-PENDING
# and are not survivors of the host run.
# First every killer runs on the UNMUTATED scratch tree and must pass. A survivor is a FAIL of this script (it is argued in docs/gate3/mutants_run*.txt, or a test is strengthened and the mutant re-run).
# Usage: bash mutate_usbptr.sh <repo-root> [label ...]
#   R0574_MUT_DIR   scratch directory (default /home/francesco/aminds-build/r0574-scratch-c2b; it must lie outside <repo-root>)
#   MUT_PLANT_ONLY=1  plants each mutant and resets, running no killer (a check that every anchor applies exactly once)
#   MUT_ELF=1         also the ELF killers (check_usb_worker.sh on the candidate image)
# exit 0 iff every mutant is killed (or ELF-PENDING); 1 on a survivor; 2 on a setup failure; 3 on a vacuous mutant.
set -u
export LC_ALL=C
SRC="$(cd "${1:?usage: mutate_usbptr.sh <repo-root> [label ...]}" && pwd)"; shift
ONLY="$*"
W="${R0574_MUT_DIR:-/home/francesco/aminds-build/r0574-scratch-c2b}"
case "${W}" in "${SRC}"/*) echo "[FAIL] the scratch directory is inside the tree"; exit 2;; esac
mkdir -p "${W}"; export TMPDIR="${W}/tmp"; mkdir -p "${TMPDIR}"
TREE="${W}/tree"
[ -e "${TREE}" ] && rm -r "${TREE}"
mkdir -p "${TREE}"
(cd "${SRC}" && git archive HEAD | tar -x -C "${TREE}") || exit 2
cp -a "${SRC}/releases/R0574_USB_Mouse_Joystick/tests/." "${TREE}/releases/R0574_USB_Mouse_Joystick/tests/" || exit 2
cp -a "${SRC}/releases/R0573_USB_Keyboard/tests/." "${TREE}/releases/R0573_USB_Keyboard/tests/" || exit 2
find "${TREE}" -type f -exec touch {} +   # git archive stamps the commit time: older than a reused build directory's objects, which would then be kept stale (R0573 found the same)
echo "=== mutate_usbptr.sh: scratch tree ${TREE} ($(cd "${SRC}" && git rev-parse --short HEAD) + the working tree's R0574 and R0573 tests/), host build ${W}/hb ==="
export R0574_TREE="${TREE}" R0574_W="${W}" R0574_ONLY="${ONLY}"
exec python3 -I -B - <<'PY'
import os, subprocess, sys
T = os.environ["R0574_TREE"]; W = os.environ["R0574_W"]; ONLY = os.environ.get("R0574_ONLY", "").split()
PLANT = os.environ.get("MUT_PLANT_ONLY") == "1"; ELF = os.environ.get("MUT_ELF") == "1"
HB = os.path.join(W, "hb"); EB = os.path.join(W, "eb")
TC = os.path.expanduser("~/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin")
ROM = "/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom"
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
    if n != 1: return "VACUOUS (%d matches of %r in %s)" % (n, old[:70], p)
    wr(p, t.replace(old, new)); return None
def edits(*e):
    def f():
        for x in e:
            r = once(*x)
            if r: return r
        return None
    return f

D = "src/hal/rpi4/"
KB, EN, WK, UB, PT, HH = D + "usb_kbd.c", D + "usb_enum.c", D + "usb_worker.c", D + "usb_boot.c", D + "usb_ptr.c", D + "usb_host.h"
FILES = (KB, EN, WK, UB, PT)

HOSTT = ["r0574_padrep", "r0574_mouse", "r0574_ptt", "r0574_named", "r0574_wire", "r0574_cells", "r0574_ptr", "r0574_ptr_tags", "r0574_kbd_r", "r0574_cells_r"]
TARGETS = "test_ptr_padrep test_ptr_mouse test_ptr_ptt test_ptr_named test_ptr_wire test_ptr_cells r0574_test_usbp_glue r0574_test_usbp_tags r0574_test_usbk_glue_r r0574_test_usbk_cells_r"
def k_host():
    rc, o = sh("nice -n 19 cmake --build %s -j3 --target %s > %s/hb.log 2>&1" % (HB, TARGETS, W))
    if rc: return None, ["BUILD"]
    dead = []
    for t in HOSTT:
        rc, o = sh("cd %s && nice -n 19 ctest -R '^%s$' --timeout 600 > %s/ct.log 2>&1" % (HB, t, W))
        if rc: dead.append(t)
    rc, o = sh("bash %s/%s/check_kbd_capture_order.sh %s" % (T, HOST, T))
    if rc: dead.append("check_kbd_capture_order")
    return True, dead
def k_elf():
    rc, o = sh("nice -n 19 cmake --build %s -j3 > %s/eb.log 2>&1" % (EB, W))
    if rc: return None, ["BUILD"]
    elf = EB + "/aminds_rpi4_boot.elf"; bd = EB + "/CMakeFiles/aminds_rpi4_boot.dir"; dead = []
    rc, o = sh("bash %s/tests/check_usb_worker.sh --objs %s %s" % (T, bd, elf))
    if rc:
        fl = [l.split()[1] for l in o.split("\n") if l.strip().startswith("[FAIL]") and len(l.split()) > 1]
        dead.append("check_usb_worker %s" % ("/".join(fl) if fl else "exit %d" % rc))
    return True, dead

# ---- the mutants ----------------------------------------------------------------------------------------------------------------------------------------
FLOORTEST = "if (usbh_kbd_free() < PTR_TIMED_NEED) {           /* N-3: deferred, the deadline NOT advanced */"
STATTEST = "if (usbh_kbd_free() < PTR_TIMED_NEED) {\n            P.pt[PT_DEFER]++;\n        } else {\n            P.next_stat"
OTHERFN = ("static void usbh_ptr_cb_other(void *ctx, uint8_t type, uint8_t arg)\n{\n    (void)ctx; (void)type; (void)arg;\n}\n\n/* the callback of the mouse converter: builds")
M = [
 # ---- MJ-13.2's list ----
 ("P01", "stlr of wr before the data stores (the shared publisher)", edits((KB,
    "        for (i = 0u; i < n; i++) {\n            c->kbw.data[(wr + i) & (USB_KBW_N - 1u)] = K.stage[i];\n        }\n        __atomic_store_n(&c->kbw.wr, wr + n, __ATOMIC_RELEASE);\n        K.kb[KB_WR] = wr + n;\n        r.published",
    "        __atomic_store_n(&c->kbw.wr, wr + n, __ATOMIC_RELEASE);\n        for (i = 0u; i < n; i++) {\n            c->kbw.data[(wr + i) & (USB_KBW_N - 1u)] = K.stage[i];\n        }\n        K.kb[KB_WR] = wr + n;\n        r.published")), "host/elf"),
 ("P02", "the room test removed from the mouse report path", edits((PT, "} else if (usbh_kbd_free() < PTR_NEED_MOUSE) {", "} else if (0) {")), "host"),
 ("P03a", "the room test removed from the floor", edits((PT, FLOORTEST, "if (0) {")), "host"),
 ("P03b", "the room test removed from the repeat", edits((PT, STATTEST, "if (0) {\n            P.pt[PT_DEFER]++;\n        } else {\n            P.next_stat")), "host"),
 ("P03c", "the room test removed from the pad report path", edits((PT, "if (usbh_kbd_free() < PTR_NEED_PAD) {             /* MJ-8.5 (b)", "if (0) {             /* MJ-8.5 (b)")), "host"),
 ("P04a", "the mouse's room threshold 15 -> 5", edits((PT, "#define PTR_NEED_MOUSE 15u", "#define PTR_NEED_MOUSE 5u")), "host"),
 ("P04b", "the pad's room threshold 5 -> 15", edits((PT, "#define PTR_NEED_PAD   5u", "#define PTR_NEED_PAD   15u")), "host"),
 ("P05", "the arm test's kind table swapped", edits((PT, "need = p->pk == 1u ? PTR_NEED_MOUSE : PTR_NEED_PAD;", "need = p->pk == 1u ? PTR_NEED_PAD : PTR_NEED_MOUSE;")), "host"),
 ("P06", "the tick called from a completion (usbh_ptr_report) and no longer from the worker", edits(
    (PT, "        n = len < 8u ? len : 8u;\n", "        n = len < 8u ? len : 8u;\n        usbh_ptr_tick(P.next_floor);\n"),
    (WK, "        usbh_ptr_tick(now);                           /* the second test", "        (void)now;                           /* the second test")), "host"),
 ("P07", "the first-run rule removed", edits((PT, "    if (P.first) {                                        /* the first call", "    if (0) {                                        /* the first call")), "host"),
 ("P08", "the floor's period 8 ms -> 80 ms", edits((WK, "usbh_ptr_init(usbh_ms(8u), usbh_ms(1000u));", "usbh_ptr_init(usbh_ms(80u), usbh_ms(1000u));")), "host"),
 ("P09", "the repeat's period 1 s -> 10 s", edits((WK, "usbh_ptr_init(usbh_ms(8u), usbh_ms(1000u));", "usbh_ptr_init(usbh_ms(8u), usbh_ms(10000u));")), "host"),
 ("P10", "SET_PROTOCOL sent to {3,0,0} (any class 3 interface that is not a keyboard)", edits((EN, "p->cls[1] == 1u && p->cls[2] == 2u && S.ptr.enabled", "p->cls[2] != 1u && S.ptr.enabled")), "host"),
 ("P11", "SET_PROTOCOL never sent to {3,1,2}", edits((EN, "p->cls[1] == 1u && p->cls[2] == 2u && S.ptr.enabled", "p->cls[1] == 1u && p->cls[2] == 9u && S.ptr.enabled")), "host"),
 ("P12", "SET_IDLE sent to a mouse (E17 for every boot interface)", edits((EN, "p->cls[2] == 1u && S.kb.enabled", "p->cls[2] != 0u && S.kb.enabled")), "host"),
 ("P13", "the STALL of E18 drives the mouse anyway", edits((EN, "                S.ptr.pt[PT_SKIP]++;\n", "                S.ptr.pt[PT_SKIP]++;\n                d->p[C.bit].pk = 1u;\n")), "host"),
 ("P14a", "the named skip removed", edits((EN, "if (usbh_named((uint32_t)d->vid << 16 | d->pid)) {      /* MJ-7.2", "if (0) {      /* MJ-7.2")), "host"),
 ("P14b", "the named test made unconditional of the magic", edits((EN, "if (__atomic_load_n(&t->magic, __ATOMIC_ACQUIRE) != USB_PTT_MAGIC || S.ptr.pad_off) {", "if (S.ptr.pad_off) {")), "host"),
 ("P14c", "the named device added to the learned list", edits((EN, "            S.ptr.pt[PD_NAMED]++;\n", "            S.ptr.pt[PD_NAMED]++;\n            usbh_drop_add((uint32_t)d->vid << 16 | d->pid);\n")), "host"),
 ("P15", "the named test compares the wrong half (pid and vid swapped)", edits((EN, "return vidpid == ((uint32_t)t->vid << 16 | (uint32_t)t->pid);", "return vidpid == ((uint32_t)t->pid << 16 | (uint32_t)t->vid);")), "host"),
 ("P16", "the pad's SW_STATE sent per report (no only-on-change)", edits((PT, "if ((uint32_t)sw != P.pad_sw_last) {", "if (1) {")), "host"),
 ("P17", "SW_STATE(0) sent at the pad's unmount", edits((PT, "            P.pad_sw_last = 0u;\n            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_SWITCH);", "            P.pad_sw_last = 0u;\n            usbh_ptr_send(AM_PKT_SW_STATE, 0u);\n            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_SWITCH);")), "host"),
 ("P18", "a non-named 3/0/0 interface classified as a pad pipe (a frame for it)", edits((EN, "        if (named && S.ptr.enabled) {\n            p->pk = 2u;", "        if (S.ptr.enabled && (named || !named)) {\n            p->pk = 2u;")), "host"),
 ("P19", "the refused pad armed", edits((PT, "    if (p->pk == 2u && P.pt[PD_MAP] == 2u) {\n        return 0;", "    if (0) {\n        return 0;"),
    (EN, "    if (p->pk == 2u && S.ptr.pt[PD_MAP] == 2u) {\n        return;", "    if (0) {\n        return;")), "host"),
 ("P20", "a pad report decoded for a pipe that is not mounted (the second pad interface's report decoded)", edits((PT, "        if (!am_hid_mount_has(&P.pmnt, (uint8_t)ws, (uint8_t)pi)) {\n            return;\n        }\n        if (usbh_kbd_free() < PTR_NEED_PAD)", "        if (usbh_kbd_free() < PTR_NEED_PAD)")), "host"),
 ("P21", "the shared publisher calls am_hid_report_init on a drop (a mouse drop resets the keyboard's unit)", edits((KB, "        r.dropped = K.stage_fr;\n    }\n    K.stage_n = 0u;\n    K.stage_fr = 0u;\n    return r;", "        r.dropped = K.stage_fr;\n        am_hid_report_init(&K.rep);\n    }\n    K.stage_n = 0u;\n    K.stage_fr = 0u;\n    return r;")), "host"),
 ("P22", "usbh_ptr_dead after usbh_publish in usbh_dead", edits((WK, "    usbh_ptr_dead();                                  /* MJ-8.8: after the keyboard's, BEFORE the publication: the one DEAD snapshot holds every unmount frame's counts */\n#endif\n    usbh_publish();", "#endif\n    usbh_publish();\n    usbh_ptr_dead();")), "host"),
 ("P23a", "the dump's record count off by one", edits((EN, "nrec = (len + 15u) / 16u;", "nrec = (len + 16u) / 16u;")), "host"),
 ("P23b", "the dump's byte order swapped", edits((EN, "<< (8u * b);       /* little-endian", "<< (8u * (3u - b));       /* little-endian")), "host"),
 ("P23c", "the dump's 16-record bound removed", edits((EN, "    if (nrec > 16u) {\n        nrec = 16u;\n    }\n    for (k = 0u; k < nrec; k++) {", "    for (k = 0u; k < nrec; k++) {")), "host"),
 ("P24a", "the mouse copy bound 8 removed", edits((PT, "n = len < 8u ? len : 8u;", "n = len;")), "host"),
 ("P24b", "the pad copy bound 64 removed", edits((PT, "n = len < 64u ? len : 64u;", "n = len;")), "host"),
 ("P25", "the pad's map copied without the maplen test", edits((PT, "    if (ml != (uint32_t)sizeof(am_pad_map_t)) {", "    if (0) {")), "host"),
 ("P26", "ptt's magic test removed", edits((PT, "    if (m != USB_PTT_MAGIC) {", "    if (0) {")), "host"),
 ("P27", "a unit callback pointer replaced by a non-glue function (K3)", edits((PT, "    P.cb = usbh_ptr_cb_mout;", "    P.cb = usbh_ptr_cb_other;\n    (void)usbh_ptr_cb_mout;"), (PT, "/* the callback of the mouse converter: builds", OTHERFN)), "elf/host"),
 ("P28", "the mouse's unmount not called on disarm", edits((EN, "                usbh_ptr_unmount(ws, C.pref & 1u);       /* MJ-6.9", "                (void)ws;       /* MJ-6.9")), "host"),
 ("P29", "the mouse tracker shared with the keyboard's (an unplugged mouse emits STATUS detached)", edits((PT, "            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_STATUS_DETACHED);", "            usbh_ptr_send(AM_PKT_STATUS, AM_PKT_STATUS_DETACHED);")), "host"),
 ("P30", "the publisher counts kb_fr for another tenant's frames", edits((KB, "        r.published = K.stage_fr;\n    } else {\n        r.dropped = K.stage_fr;", "        r.published = K.stage_fr;\n        K.kb[KB_FR] += K.stage_fr;\n    } else {\n        r.dropped = K.stage_fr;")), "host"),
 ("P31", "the publisher counts kb_drop for another tenant's frames", edits((KB, "    } else {\n        r.dropped = K.stage_fr;\n    }\n    K.stage_n = 0u;", "    } else {\n        r.dropped = K.stage_fr;\n        K.kb[KB_DROP] += K.stage_fr;\n    }\n    K.stage_n = 0u;")), "host"),
 ("P32", "usbh_kbd_stage_guard resets the keyboard's unit", edits((KB, "        K.stage_over = 0u;\n    }\n    return n;\n}\n#else", "        K.stage_over = 0u;\n        am_hid_report_init(&K.rep);\n    }\n    return n;\n}\n#else")), "host"),
 ("P33", "the parked report never fed", edits((PT, "if (P.pend_len != 0u && usbh_kbd_free() >= PTR_NEED_MOUSE) {", "if (0) {")), "host"),
 ("P34", "the parked report fed before the room test", edits((PT, "if (P.pend_len != 0u && usbh_kbd_free() >= PTR_NEED_MOUSE) {", "if (P.pend_len != 0u) {")), "host"),
 ("P35a", "the mouse pipe armed while the slot is occupied (usbh_ptr_arm_ok)", edits((PT, "if (usbh_kbd_free() >= need && !(p->pk == 1u && P.pend_len != 0u)) {", "if (usbh_kbd_free() >= need) {")), "host"),
 ("P35b", "the mouse pipe armed while the slot is occupied (usbh_ptr_hold_poll)", edits((PT, "if (p->pk != 0u && p->held && !(p->pk == 1u && P.pend_len != 0u)\n", "if (p->pk != 0u && p->held\n")), "host"),
 ("P36", "the slot overwritten by a second report (no occupied test)", edits((PT, "        if (P.pend_len != 0u) {                           /* MJ-8.10 (2)", "        if (0) {                           /* MJ-8.10 (2)")), "host"),
 ("P37", "the slot not emptied at an unmount", edits((PT, "        P.pend_len = 0u;\n        P.pt[PT_PDROP]++;", "        P.pt[PT_PDROP]++;")), "host"),
 ("P38", "the slot fed from usbh_ptr_report", edits((PT, "    if (p->pk == 1u) {\n        if (len < AM_MOUSE_REPORT_MIN_LEN) {",
    "    if (p->pk == 1u) {\n        if (P.pend_len != 0u && usbh_kbd_free() >= PTR_NEED_MOUSE) {\n            uint8_t t8[8];\n            uint32_t q, n8 = P.pend_len;\n            for (q = 0u; q < n8; q++) {\n                t8[q] = P.pend[q];\n            }\n            P.pend_len = 0u;\n            P.pt[PT_UNPARK]++;\n            usbh_ptr_feed(t8, n8);\n        }\n        if (len < AM_MOUSE_REPORT_MIN_LEN) {")), "host"),
 ("P39a", "the tick continues after usbh_dead", edits((PT, "            if (S.phase == USB_ST_DEAD) {\n                return;                                   /* N-11", "            if (0) {\n                return;                                   /* N-11")), "host"),
 ("P39b", "the tick called without the second S.phase test after hold_poll (N-1)", edits((WK, "    if (S.phase != USB_ST_DEAD) {\n        usbh_ptr_tick(now);", "    {\n        usbh_ptr_tick(now);")), "host"),
 ("P40", "the arm refusal for the occupied slot does not set the held flag (C-A)", edits((PT, "    if (!p->held) {\n        p->held = 1u;\n        P.pt[p->pk == 1u ? PT_HOLD : PD_HOLD]++;", "    if (usbh_kbd_free() >= need) {\n        return 0;\n    }\n    if (!p->held) {\n        p->held = 1u;\n        P.pt[p->pk == 1u ? PT_HOLD : PD_HOLD]++;")), "host"),
 # ---- N-3's R1-R8 ----
 ("R1", "floor and repeat threshold 15 -> 5 (the old text; N-2's defect)", edits((PT, "#define PTR_TIMED_NEED (5u + PTR_EDGE_RESERVE)", "#define PTR_TIMED_NEED (5u)")), "host"),
 ("R2", "floor and repeat threshold 15 -> 10", edits((PT, "#define PTR_TIMED_NEED (5u + PTR_EDGE_RESERVE)", "#define PTR_TIMED_NEED (10u)")), "host"),
 ("R3", "floor and repeat threshold 15 -> 20", edits((PT, "#define PTR_TIMED_NEED (5u + PTR_EDGE_RESERVE)", "#define PTR_TIMED_NEED (20u)")), "host"),
 ("R4", "the repeat's threshold left at 5 (the floor at 15)", edits((PT, STATTEST, "if (usbh_kbd_free() < 5u) {\n            P.pt[PT_DEFER]++;\n        } else {\n            P.next_stat")), "host"),
 ("R5", "the floor's threshold left at 5 (the repeat at 15)", edits((PT, FLOORTEST, "if (usbh_kbd_free() < 5u) {           /* N-3: deferred, the deadline NOT advanced */")), "host"),
 ("R6", "free read once per tick and reused for the repeat's test", edits((PT, "    usbh_pub_t r;\n\n    if (!P.enabled || am_hid_mount_count(&P.mmnt) == 0u) {", "    usbh_pub_t r;\n    uint32_t fr0 = usbh_kbd_free();\n\n    if (!P.enabled || am_hid_mount_count(&P.mmnt) == 0u) {"),
    (PT, FLOORTEST, "if (fr0 < PTR_TIMED_NEED) {           /* N-3: deferred, the deadline NOT advanced */"),
    (PT, STATTEST, "if (fr0 < PTR_TIMED_NEED) {\n            P.pt[PT_DEFER]++;\n        } else {\n            P.next_stat")), "host"),
 ("R7", "the reserve applied to the mouse report's room test (15 -> 25)", edits((PT, "} else if (usbh_kbd_free() < PTR_NEED_MOUSE) {", "} else if (usbh_kbd_free() < 25u) {")), "host"),
 ("R8", "the reserve applied to the pad report's room test (5 -> 15)", edits((PT, "if (usbh_kbd_free() < PTR_NEED_PAD) {             /* MJ-8.5 (b)", "if (usbh_kbd_free() < 15u) {             /* MJ-8.5 (b)")), "host"),
 # ---- places the tests may not watch (found by reading the new code) ----
 ("Q01", "usbh_kbd_free: one frame too much room", edits((KB, "    return USB_KBW_N - (K.kb[KB_WR] - __atomic_load_n(&S.cells->kbr.rd, __ATOMIC_ACQUIRE));\n}\n\n/* MJ-8.3 (3): an overrun", "    return USB_KBW_N - (K.kb[KB_WR] - __atomic_load_n(&S.cells->kbr.rd, __ATOMIC_ACQUIRE)) + 5u;\n}\n\n/* MJ-8.3 (3): an overrun")), "host"),
 ("Q02", "usbh_ptr_finish: the stage guard never called", edits((PT, "uint32_t over = guard != 0u ? usbh_kbd_stage_guard() : 0u;", "uint32_t over = guard != 0u ? 0u : 0u;")), "host"),
 ("Q03", "usbh_ptr_finish: no usbh_dead after the overrun", edits((PT, "        usbh_dead(USBH_WHY_PTR);\n", "")), "host"),
 ("Q04", "usbh_ptr_feed: pt_fr not counted", edits((PT, "    r = usbh_ptr_finish(1u);\n    P.pt[PT_FR] += r.published;\n", "    r = usbh_ptr_finish(1u);\n")), "host"),
 ("Q05", "usbh_ptr_feed: pt_drop not counted", edits((PT, "    P.pt[PT_FR] += r.published;\n    P.pt[PT_DROP] += r.dropped;\n}", "    P.pt[PT_FR] += r.published;\n}")), "host"),
 ("Q06", "the pad's pd_chg not counted", edits((PT, "            P.pt[PD_CHG] += r.published;\n", "")), "host"),
 ("Q07", "the pad's pd_drop not counted at a change", edits((PT, "            P.pt[PD_CHG] += r.published;\n            P.pt[PD_DROP] += r.dropped;\n", "            P.pt[PD_CHG] += r.published;\n")), "host"),
 ("Q08", "pt_mount counts at the staging, not from the publisher's result", edits((PT, "            P.pt[PT_MOUNT] += r.published;\n", "            P.pt[PT_MOUNT] += 1u;\n")), "host"),
 ("Q09", "pd_mount not counted", edits((PT, "            P.pt[PD_MOUNT] += r.published;\n", "")), "host"),
 ("Q10", "the pad's pad_sw_last not reset at mount", edits((PT, "            P.pad_sw_last = 0u;\n            usbh_ptr_send(AM_PKT_DEV_STATUS, (uint8_t)(AM_PKT_DEV_SWITCH | AM_PKT_DEV_ATTACHED));", "            usbh_ptr_send(AM_PKT_DEV_STATUS, (uint8_t)(AM_PKT_DEV_SWITCH | AM_PKT_DEV_ATTACHED));")), "host"),
 ("Q11", "the pad's attach frame 0x03 -> 0x01", edits((PT, "usbh_ptr_send(AM_PKT_DEV_STATUS, (uint8_t)(AM_PKT_DEV_SWITCH | AM_PKT_DEV_ATTACHED));", "usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_ATTACHED);")), "host"),
 ("Q12", "the refused pad's frame 0x06 -> 0x02", edits((PT, "(uint8_t)(AM_PKT_DEV_SWITCH | PTR_DEV_UNSUPPORTED)", "(uint8_t)(AM_PKT_DEV_SWITCH)")), "host"),
 ("Q13", "the repeat's frame is DETACHED instead of ATTACHED", edits((PT, "            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_ATTACHED);\n            r = usbh_ptr_finish(1u);\n            P.pt[PT_STAT]", "            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_STATUS_DETACHED);\n            r = usbh_ptr_finish(1u);\n            P.pt[PT_STAT]")), "host"),
 ("Q14", "the floor's deadline compare > instead of >=", edits((PT, "if ((int64_t)(now - P.next_floor) >= 0) {", "if ((int64_t)(now - P.next_floor) > 0) {")), "host"),
 ("Q15", "the floor's deadline not advanced after an emission", edits((PT, "            P.next_floor = now + P.floor_period;\n            am_mouse_report_floor", "            am_mouse_report_floor")), "host"),
 ("Q16", "the repeat's deadline not advanced after an emission", edits((PT, "            P.next_stat = now + P.stat_period;\n            usbh_ptr_send", "            usbh_ptr_send")), "host"),
 ("Q17", "the tick runs with no mouse mounted", edits((PT, "    if (!P.enabled || am_hid_mount_count(&P.mmnt) == 0u) {", "    if (!P.enabled) {")), "host"),
 ("Q18", "the tick's compare unsigned (breaks at the counter's wrap)", edits((PT, "if ((int64_t)(now - P.next_stat) >= 0) {", "if (now >= P.next_stat) {")), "host"),
 ("Q19", "the mount does not set the first-run flag", edits((PT, "            P.first = 1u;\n", "")), "host"),
 ("Q20", "the mouse unit not initialised at mount", edits((PT, "        if (am_hid_mount_add(&P.mmnt, (uint8_t)ws, (uint8_t)pi)) {\n            am_mouse_report_init(&P.mouse);\n            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_ATTACHED);", "        if (am_hid_mount_add(&P.mmnt, (uint8_t)ws, (uint8_t)pi)) {\n            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_ATTACHED);")), "host"),
 ("Q21", "the mouse unit not initialised at unmount", edits((PT, "            am_mouse_report_init(&P.mouse);              /* the buttons and the residuals are forgotten */\n", "")), "host"),
 ("Q22", "the slot emptied after the unmount frame is staged (a report parked before the unplug survives the order)", edits((PT, "            usbh_ptr_slot_drop();                        /* BEFORE the frame is staged */\n", "")), "host"),
 ("Q23", "the short mouse report fed (the length test removed)", edits((PT, "        if (len < AM_MOUSE_REPORT_MIN_LEN) {", "        if (len == 0xFFFFu) {")), "host"),
 ("Q24", "the zero-length pad report decoded", edits((PT, "        if (len == 0u) {\n            return;\n        }", "")), "host"),
 ("Q25", "the mouse report taken whole for a report not mounted (the mount test removed)", edits((PT, "        if (!am_hid_mount_has(&P.mmnt, (uint8_t)ws, (uint8_t)pi)) {\n            return;\n        }", "")), "host"),
 ("Q26", "the pad report: PD_REP not counted", edits((PT, "        P.pt[PD_REP]++;\n", "")), "host"),
 ("Q27", "the mouse feed: PT_REP not counted (the report path)", edits((PT, "    P.pt[PT_REP]++;\n    am_mouse_report_feed(&P.mouse, rep, (uint16_t)n, P.cb, &S);\n    r = usbh_ptr_finish(1u);", "    am_mouse_report_feed(&P.mouse, rep, (uint16_t)n, P.cb, &S);\n    r = usbh_ptr_finish(1u);")), "host"),
 ("Q28", "the parked report: PT_PARK not counted", edits((PT, "            P.pt[PT_PARK]++;\n", "")), "host"),
 ("Q29", "the parked report's length stored short", edits((PT, "P.pend_len = (uint8_t)n;", "P.pend_len = (uint8_t)(n - 1u);")), "host"),
 ("Q30", "hold_poll: the pipe armed with the held flag still set", edits((PT, "                p->held = 0u;\n                usbh_pipe_arm(w, k);", "                usbh_pipe_arm(w, k);\n                p->held = 0u;")), "host"),
 ("Q31", "usbh_ptr_arm_ok: pt_hold not counted", edits((PT, "        P.pt[p->pk == 1u ? PT_HOLD : PD_HOLD]++;\n", "")), "host"),
 ("Q32", "usbh_ptr_arm_ok: the held flag not cleared when room returns", edits((PT, "    if (usbh_kbd_free() >= need && !(p->pk == 1u && P.pend_len != 0u)) {\n        p->held = 0u;\n        return 1;", "    if (usbh_kbd_free() >= need && !(p->pk == 1u && P.pend_len != 0u)) {\n        return 1;")), "host"),
 ("Q33", "usbh_kbd_hold_poll arms a mouse or pad pipe by the keyboard's need (the pk continue removed)", edits((KB, "            if (S.s[w].p[k].pk != 0u) {\n                continue;", "            if (0) {\n                continue;")), "host"),
 ("Q34", "the worker's hold_poll for the pointing glue not called", edits((WK, "        usbh_ptr_hold_poll();                         /* MJ-8.4", "        (void)now;                         /* MJ-8.4")), "host"),
 ("Q35", "usbh_ptr_init: the keyboard glue's enabled flag not honoured", edits((PT, "    if (!K.enabled) {\n        return;                                          /* one wire", "    if (0) {\n        return;                                          /* one wire")), "host"),
 ("Q36", "usbh_ptr_init: the refused state (2) read as 1", edits((PT, "P.pt[PD_MAP] = S.cells->ptt.state == 2u ? 2u : 1u;", "P.pt[PD_MAP] = 1u;")), "host"),
 ("Q37", "the publisher: n < room (the exact fit dropped)", edits((KB, "    if (n <= room) {\n        for (i = 0u; i < n; i++) {\n            c->kbw.data[(wr + i) & (USB_KBW_N - 1u)] = K.stage[i];\n        }\n        __atomic_store_n(&c->kbw.wr, wr + n, __ATOMIC_RELEASE);\n        K.kb[KB_WR] = wr + n;\n        r.published", "    if (n < room) {\n        for (i = 0u; i < n; i++) {\n            c->kbw.data[(wr + i) & (USB_KBW_N - 1u)] = K.stage[i];\n        }\n        __atomic_store_n(&c->kbw.wr, wr + n, __ATOMIC_RELEASE);\n        K.kb[KB_WR] = wr + n;\n        r.published")), "host"),
 ("Q38", "the publisher: kb_wr not updated", edits((KB, "        K.kb[KB_WR] = wr + n;\n        r.published", "        r.published")), "host"),
 ("Q39", "the keyboard's publish_k: kb_fr not counted", edits((KB, "    K.kb[KB_FR] += p.published;\n    if (p.dropped != 0u) {", "    if (p.dropped != 0u) {")), "host"),
 ("Q40", "the keyboard's publish_k: the unit's resync removed", edits((KB, "        K.kb[KB_DROP] += p.dropped;\n        am_hid_report_init(&K.rep);", "        K.kb[KB_DROP] += p.dropped;")), "host"),
 ("Q41", "usbh_ptr_unmount for a freed slot not called (usbh_ws_free)", edits((EN, "                usbh_ptr_unmount(ws, pp);\n", "")), "host"),
 ("Q42", "the classification ignores the 3/0/0 class (any HID interface of the named device)", edits((EN, "p->cls[0] != 3u || p->cls[1] != 0u || p->cls[2] != 0u) {\n            continue;", "p->cls[0] != 3u) {\n            continue;")), "host"),
 ("Q43", "E18 for a mouse: the success path does not mark the pipe", edits((EN, "                S.ptr.pt[PT_PROT_OK]++;\n                d->p[C.bit].pk = 1u;", "                S.ptr.pt[PT_PROT_OK]++;")), "host"),
 ("Q44", "E18 for a mouse: the failure does not abandon the device", edits((EN, "                    S.ptr.pt[PT_PROT_FAIL]++;\n                    usbh_abandon(18u, o->code, 2u);\n                    return;", "                    S.ptr.pt[PT_PROT_FAIL]++;")), "host"),
 ("Q45", "the mouse report dispatch: no usbh_ptr_arm_ok after the report (re-arm unconditional)", edits((EN, "                (void)usbh_ptr_arm_ok(ws, pi);\n            }\n#endif\n            usbh_pipe_arm(ws, pi);", "            }\n#endif\n            usbh_pipe_arm(ws, pi);")), "host"),
 ("Q46", "the CC_MISSED arm without usbh_ptr_arm_ok", edits((EN, "        (void)usbh_ptr_arm_ok(ws, pi);\n#endif\n        usbh_pipe_arm(ws, pi);                           /* counted only", "#endif\n        usbh_pipe_arm(ws, pi);                           /* counted only")), "host"),
 ("Q47", "the J_EPRESET re-arm without usbh_ptr_arm_ok", edits((EN, "        (void)usbh_ptr_arm_ok(ws, C.pref & 1u);\n#endif\n        usbh_pipe_arm(ws, C.pref & 1u);", "#endif\n        usbh_pipe_arm(ws, C.pref & 1u);")), "host"),
 ("Q48", "E16: the arm without usbh_ptr_arm_ok", edits((EN, "        (void)usbh_ptr_arm_ok(ws, k);\n", "")), "host"),
 ("Q49", "E16: usbh_ptr_mount not called", edits((EN, "            usbh_ptr_mount(ws, k);                       /* MJ-6.4", "            (void)k;                       /* MJ-6.4")), "host"),
 ("Q50", "the report dispatch: usbh_ptr_report not called for a pointing pipe", edits((EN, "                usbh_ptr_report(ws, pi, p->len);         /* MJ-6.7", "                (void)p->len;         /* MJ-6.7")), "host"),
 ("Q51", "core 0: the pad table's magic stored BEFORE the table", edits((UB, "        __atomic_store_n(&g_usb_cells.ptt.magic, USB_PTT_MAGIC, __ATOMIC_RELEASE);\n", ""),
    (UB, "        for (pi = 0u; pi < (uint32_t)sizeof g_usb_cells.ptt.map; pi++) {", "        __atomic_store_n(&g_usb_cells.ptt.magic, USB_PTT_MAGIC, __ATOMIC_RELEASE);\n        for (pi = 0u; pi < (uint32_t)sizeof g_usb_cells.ptt.map; pi++) {")), "host"),
 ("Q52", "core 0: the pad table's state always 1", edits((UB, "g_usb_cells.ptt.state = ok ? 1u : 2u;", "g_usb_cells.ptt.state = ok ? 1u : 1u;")), "host"),
 ("Q53", "core 0: the pad table's maplen wrong", edits((UB, "g_usb_cells.ptt.maplen = (uint32_t)sizeof pmap;", "g_usb_cells.ptt.maplen = (uint32_t)sizeof pmap + 1u;")), "host"),
 ("Q54", "core 0: the pad table's pid not stored", edits((UB, "        g_usb_cells.ptt.pid = AM_PAD_QUIRK_CPRO_PID;\n", "")), "host"),
 ("Q55", "usbh_publish: the pt counters not copied into the seqlock", edits((WK, "        st->pt[i] = S.ptr.pt[i];", "        st->pt[i] = 0u;")), "host"),
 ("Q56", "usb0_read_stat: the pt counters not copied", edits((UB, "            o->pt[i] = st->pt[i];", "            o->pt[i] = 0u;")), "host"),
 ("Q57", "the mouse unit initialised neither at mount nor at unmount (Q20 and Q21 together)", edits((PT, "        if (am_hid_mount_add(&P.mmnt, (uint8_t)ws, (uint8_t)pi)) {\n            am_mouse_report_init(&P.mouse);\n            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_ATTACHED);", "        if (am_hid_mount_add(&P.mmnt, (uint8_t)ws, (uint8_t)pi)) {\n            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_ATTACHED);"),
    (PT, "            am_mouse_report_init(&P.mouse);              /* the buttons and the residuals are forgotten */\n", "")), "host"),
 ("Q58", "the pad's last switch word reset neither at mount nor at unmount (Q10 and its twin together)", edits((PT, "            P.pad_sw_last = 0u;\n            usbh_ptr_send(AM_PKT_DEV_STATUS, (uint8_t)(AM_PKT_DEV_SWITCH | AM_PKT_DEV_ATTACHED));", "            usbh_ptr_send(AM_PKT_DEV_STATUS, (uint8_t)(AM_PKT_DEV_SWITCH | AM_PKT_DEV_ATTACHED));"),
    (PT, "            P.pad_sw_last = 0u;\n            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_SWITCH);", "            usbh_ptr_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_SWITCH);")), "host"),
]

def run_mutant(label, edit, fam):
    saved = {p: rd(p) for p in FILES}
    r = edit()
    res = None
    if r:
        res = ("VAC", r)
    elif PLANT:
        res = ("PLANTED", "")
    elif "elf" in fam and "host" not in fam and not ELF:
        res = ("PENDING", "")
    else:
        killers = []
        ok, d = k_host()
        if ok is None: res = ("VAC", "the host build fails (a mutant that does not compile kills nothing)")
        else:
            killers += d
            if ELF and "elf" in fam and not killers:
                ok, d = k_elf()
                if ok is None: res = ("VAC", "the image build fails")
                else: killers += d
        if res is None:
            if killers: res = ("KILLED", killers)
            elif "elf" in fam and not ELF: res = ("PENDING", "")
            else: res = ("SURVIVED", "")
    for p, t in saved.items(): wr(p, t)
    return res

def baseline():
    if PLANT: return True
    rc, o = sh("nice -n 19 cmake -S %s -B %s > %s/cfg.log 2>&1" % (T, HB, W))
    if rc: print("[FAIL] the host configure fails"); return False
    ok, d = k_host()
    print("  baseline host   %s" % ("PASS" if ok and not d else "FAIL " + " ".join(d)))
    return bool(ok) and not d

if not baseline():
    print("[FAIL] the unmutated scratch tree does not pass: no mutant is run"); sys.exit(2)
n = 0; killed = 0; surv = []; vac = []; pend = []
for label, what, edit, fam in M:
    if ONLY and label not in ONLY: continue
    n += 1
    st, info = run_mutant(label, edit, fam)
    if st == "VAC": vac.append(label); print("  %-5s VACUOUS  %s: %s" % (label, what, info))
    elif st == "PLANTED": print("  %-5s planted  %s" % (label, what))
    elif st == "PENDING": pend.append(label); print("  %-5s ELF-PENDING  [%s]" % (label, what))
    elif st == "KILLED": killed += 1; print("  %-5s KILLED by %s   [%s]" % (label, info[0], what)); print("        all killers: %s" % ", ".join(info))
    else: surv.append(label); print("  %-5s SURVIVED  [%s]" % (label, what))
    sys.stdout.flush()
print("mutants run: %d; killed: %d/%d; survivors: %s; elf-pending: %s; vacuous: %s" % (n, killed, n, surv or "none", pend or "none", vac or "none"))
sys.exit(3 if vac else (1 if surv else 0))
PY
