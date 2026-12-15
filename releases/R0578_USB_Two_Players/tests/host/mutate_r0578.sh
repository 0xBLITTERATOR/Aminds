#!/usr/bin/env bash
#
# mutate_r0578.sh - R0578's MUTANTS (ADR-0034 Amendment A3, ADR-0093 Amendment A3, ADR-0090 Amendment A7, ADR-0068 Amendment A3, ADR-0086 Amendment A7, ADR-0069 Amendment A2, RATIFIED by
# Francesco 2026-12-03, "a: ratifico (Recommended)"; specs/usb_two_players.txt revision 4, section 10.1, AT-7): each a HAND-APPLIED edit of ONE file of a scratch CLONE of the tree (a `git clone
# --shared` of <repo root> at HEAD, the working tree's tracked files and this release's folder copied over it, outside every work tree; the file restored after each mutant), each anchor matching
# exactly once (else VACUOUS), each required to be caught by ITS NAMED TEST run on the scratch clone; M0 (no mutant) must pass every named test. The list is section 10.1's (M16 withdrawn at rev 2,
# M42 never assigned); where 10.1 names two faults under one number, each is its own mutant (a, b).
# The named tests: T-MODEL/T-PORT/T-MENU/T-WIREBITS/T-HASH (b) = r0578_test_tp_model <group>; T-HASH (a) = compare_tp_hash.py; T-ASSIGN = r0578_test_tp_assign; T-E2E = r0578_test_tp_e2e;
# T-ID (b) = the image -DAMINDS_USB_PAD2=OFF built from the scratch and compared with kernel8-r0577-shipped.img's sha256; T-FW = check_tp_firmware.sh; T-ID (e) = off_preprocessed_identity_r0578.sh;
# T-FROZEN = releases/R0568_USB_Enumeration/tests/host/check_usbh_structure.sh (a) (the chain with R0578_DECLARED) and tests/check_smp_barrier.sh B12 (R0541_CCO_PIN).
# Output: one line per mutant, KILLED / SURVIVED / VACUOUS / ERROR; exit 0 iff M0 passes and every mutant is KILLED by its named test.
# Usage: bash mutate_r0578.sh [<repo root>] [--only "M1 M5a ..."]        (R0578_J = make jobs, default 3)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"; [ $# -gt 0 ] && [ "${1#--}" = "$1" ] && { ROOT="$(cd "$1" && pwd)"; shift; }
ONLY=""; [ "${1:-}" = --only ] && ONLY=" $2 "
export PATH="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}:${PATH}"
export SOURCE_DATE_EPOCH=1795003200
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image: the scratch configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable is deleted.]
W="$(mktemp -d "${TMPDIR:-/tmp}/r0578_mut.XXXXXX")"; trap 'rm -rf "${W}"' EXIT
d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
S="${W}/t"
git clone --quiet --shared --no-checkout "${ROOT}" "${S}" && git -C "${S}" checkout --quiet --detach "$(git -C "${ROOT}" rev-parse HEAD)" || { echo "[FAIL] the scratch clone"; exit 2; }
( cd "${ROOT}" && git ls-files -z | tar --null -T - -c 2>/dev/null ) | tar -x -C "${S}" || { echo "[FAIL] the scratch copy"; exit 2; }
cp -r "${ROOT}/releases/R0578_USB_Two_Players/tests" "${S}/releases/R0578_USB_Two_Players/"
echo "=== R0578 mutate_r0578.sh: the scratch clone ${S} of ${ROOT} ($(git -C "${ROOT}" rev-parse --short HEAD) + the working tree) ==="
exec python3 -I -B - "${S}" "${ROOT}" "${W}" "${ONLY}" "${R0578_J:-3}" <<'PY'
import os, subprocess, sys
S, ROOT, W, ONLY, J = sys.argv[1:6]
T = "releases/R0578_USB_Two_Players/tests/host"
MOD = "src/machine/am_pointing_model.c"; PH = "include/aminds/am_input_port.h"; PC = "src/hal/am_input_port.c"; BR = "src/hal/am_input_bridge.c"
DM = "src/hal/rpi4/am_disk_menu.c"; UP = "src/hal/rpi4/usb_ptr.c"; PK = "include/aminds/am_packet.h"; CM = "src/hal/rpi4/CMakeLists.txt"
F77_SHA = "9fb6c8220b4bba52c073c33cac28517813e341dfcc6ccc5ad626354ab589e8bf"
env = dict(os.environ, TMPDIR=os.environ.get("TMPDIR", "/tmp"))
HB = os.path.join(W, "hb")
def sh(cmd, e=env):
    r = subprocess.run(cmd, shell=True, cwd=S, env=e, capture_output=True, text=True, errors="replace")
    return r.returncode, r.stdout + r.stderr
TARGETS = {"model": ["r0578_test_tp_model"], "hash": ["r0578_test_tp_hash_default", "r0578_test_tp_hash_tp"], "assign": ["r0578_test_tp_assign"], "e2e": ["r0578_test_tp_e2e"]}
def hb(keys):
    tg = " ".join(t for k in keys for t in TARGETS.get(k, []))
    if not tg: return 0, ""
    return sh("nice -n 19 cmake --build %s -j%s --target %s" % (HB, J, tg))
def test(key):   # -> (rc, output): rc != 0 means the test FAILED (the mutant is killed)
    if key in ("model", "port", "menu", "wirebits", "hashdiff", "rec"):
        rc, o = hb(["model"])
        if rc: return 99, "BUILD " + o[-600:]
        return sh("%s/r0578_test_tp_model %s" % (HB, key))
    if key == "hash":
        rc, o = hb(["hash"])
        if rc: return 99, "BUILD " + o[-600:]
        return sh("python3 -I -B %s/compare_tp_hash.py %s/r0578_test_tp_hash_default %s/r0578_test_tp_hash_tp 1000" % (T, HB, HB))
    if key in ("assign", "e2e"):
        rc, o = hb([key])
        if rc: return 99, "BUILD " + o[-600:]
        return sh("timeout 900 %s/r0578_test_tp_%s" % (HB, key))
    if key == "f77":   # T-ID (b): the shipped default with -DAMINDS_USB_PAD2=OFF must stay kernel8-r0577-shipped.img
        b = os.path.join(W, "b-f77"); sh("rm -rf %s" % b)
        rc, o = sh("cmake -B %s -S %s/src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=%s/tools/rpi4-baremetal.toolchain.cmake -DAMINDS_IMAGE_NAME=r0577-f -DAMINDS_KICKSTART_ROM=ON -DAMINDS_DISK_IMAGE=Wb13_1.adf "
                   "-DAMINDS_USB_PAD2=OFF > %s.cfg.log 2>&1 && nice -n 19 cmake --build %s -j%s > %s.build.log 2>&1" % (b, S, S, b, b, J, b))
        if rc: return 1, "the image did not build"
        rc, o = sh("sha256sum %s/kernel8.img" % b)
        got = o.split()[0] if o else ""
        return (0 if got == F77_SHA else 1), "r0577-f with PAD2 OFF: %s (want %s)" % (got[:16], F77_SHA[:16])
    if key == "fw":
        return sh("bash %s/check_tp_firmware.sh %s" % (T, S))
    if key == "offpp":
        return sh("bash %s/off_preprocessed_identity_r0578.sh --objects %s/bb-f %s" % (T, W, S))
    if key == "usbh":
        return sh("bash releases/R0568_USB_Enumeration/tests/host/check_usbh_structure.sh --root %s" % S)
    if key == "barrier":
        return sh("bash tests/check_smp_barrier.sh", dict(env, BAR_ROOT=S, BAR_GIT=S))
    raise SystemExit("unknown test " + key)
NAME = {"model": "T-MODEL", "port": "T-PORT", "menu": "T-MENU", "wirebits": "T-WIREBITS", "hashdiff": "T-HASH (b)", "rec": "T-REC", "hash": "T-HASH (a)", "assign": "T-ASSIGN",
        "e2e": "T-E2E", "f77": "T-ID (b)", "fw": "T-FW", "offpp": "T-ID (e)", "usbh": "T-FROZEN (check_usbh_structure (a))", "barrier": "T-FROZEN (check_smp_barrier B12)"}
# ---------------------------------------------------------------- the mutants: (id, file, [(anchor, replacement), ...], named test, what)
CASEX = ("            if ((fr & PADF_OFF) != 0u) {\n                usbh_ptr_send(AM_PKT_DEV_STATUS, (uint8_t)(AM_PKT_DEV_SWITCH | AM_PKT_DEV_P2));\n                P.p2_on = 0u;\n                P.p2_sent = 0u;\n            }\n"
         "            if ((fr & PADF_SW1) != 0u) {\n                usbh_ptr_send(AM_PKT_SW_STATE, (uint8_t)t1);\n                P.pd_sent = (uint8_t)t1;\n            }\n            if ((fr & PADF_ON) != 0u) {\n")
CASEX_M = ("            if ((fr & PADF_SW1) != 0u) {\n                usbh_ptr_send(AM_PKT_SW_STATE, (uint8_t)t1);\n                P.pd_sent = (uint8_t)t1;\n            }\n"
           "            if ((fr & PADF_OFF) != 0u) {\n                usbh_ptr_send(AM_PKT_DEV_STATUS, (uint8_t)(AM_PKT_DEV_SWITCH | AM_PKT_DEV_P2));\n                P.p2_on = 0u;\n                P.p2_sent = 0u;\n            }\n            if ((fr & PADF_ON) != 0u) {\n")
CASEY = ("        } else {\n            if ((fr & PADF_SW2) != 0u) {\n                usbh_ptr_send(AM_PKT_SW_STATE, (uint8_t)(AM_PKT_SW_P2 | t2));\n                P.p2_sent = (uint8_t)t2;\n            }\n"
         "            if ((fr & PADF_SW1) != 0u) {\n                usbh_ptr_send(AM_PKT_SW_STATE, (uint8_t)t1);\n                P.pd_sent = (uint8_t)t1;\n            }\n        }\n        P.pd_dirty = 0u;\n")
CASEY_M = ("        } else {\n            if ((fr & PADF_SW1) != 0u) {\n                usbh_ptr_send(AM_PKT_SW_STATE, (uint8_t)t1);\n                P.pd_sent = (uint8_t)t1;\n            }\n"
           "            if ((fr & PADF_SW2) != 0u) {\n                usbh_ptr_send(AM_PKT_SW_STATE, (uint8_t)(AM_PKT_SW_P2 | t2));\n                P.p2_sent = (uint8_t)t2;\n            }\n        }\n        P.pd_dirty = 0u;\n")
REL = "        if (m->p2 == AM_PTR_P2_RELEASE) {\n            present_switch_on(m, m->ptr_port, 0u);\n        }\n        expand_motion(m);\n"
MUT = [
 ("M1", MOD, [("        present_switch_on(m, m->ptr_port, m->sw2);\n", "        present_switch_on(m, m->sw_port, m->sw2);\n")], "model", "player 2 presented on sw_port"),
 ("M2", MOD, [("            m->p2  = AM_PTR_P2_RELEASE;            /* the mouse's attach EDGE", "            (void)0;                               /* the mouse's attach EDGE")], "model", "the mouse's attach edge does not release player 2"),
 ("M3", MOD, [("                    m->p2 = AM_PTR_P2_RELEASE;\n                }\n                m->sw2 = 0u;\n", "                    m->p2 = AM_PTR_P2_RELEASE;\n                }\n")], "model", "a player-2 detach does not clear sw2"),
 ("M4", MOD, [("    if (p->sw2 != 0u || p->p2 != 0u) {", "    if (1) {")], "hash", "the hash fold unconditional"),
 ("M5a", MOD, [("        LH(p->sw2); LH(p->p2);\n", "        LH(p->p2);\n")], "hashdiff", "the hash omits sw2"),
 ("M5b", MOD, [("        LH(p->sw2); LH(p->p2);\n", "        LH(p->sw2);\n")], "hashdiff", "the hash omits p2"),
 ("M6", PH, [("(((arg & AM_PKT_DEV_P2) != 0u) ? 2u : 1u)", "(((arg & AM_PKT_DEV_P2) != 0u) ? 1u : 1u)")], "port", "dev_class maps class 2 to 1"),
 ("M7", BR, [("    emit_pointing(b, AM_PTR_EV_SW,  AM_PKT_SW_P2);", "    (void)0;")], "wirebits", "the gap clear omits SW2"),
 ("M8a", DM, [("        dm_push_ptr(port, AM_PTR_EV_SW, (uint8_t)(AM_PKT_SW_P2 | m->sw2_wire));", "        (void)0;")], "menu", "the menu does not replay sw2_wire at close"),
 ("M8b", DM, [("            if (cls == 2u) {\n                m->sw2_wire = 0u;\n", "            if (cls == 2u) {\n")], "menu", "the menu does not clear sw2_wire at a class-2 detach"),
 ("M9", UP, [("        if (d0 == PAD_NO_DEV || P.ps[i].ord < k0) {", "        if (d0 == PAD_NO_DEV || P.ps[i].dev < d0) {")], "assign", "the order by worker slot instead of mount order"),
 ("M10", UP, [("    if (v != AM_HID_SEL_DRIVEN) {\n        res->rid = v == AM_HID_SEL_MULTIPKT ? info.bad_rid : 0u;\n",
               "    if (v == AM_HID_SEL_NOTJOY && (sl = usbh_pad_slot_alloc()) != 0u) {   /* M10: the receiver's interface takes a slot */\n        p->pm = (uint8_t)sl;\n        res->verdict = AM_HID_SEL_DRIVEN;\n        return AM_HID_SEL_DRIVEN;\n    }\n"
               "    if (v != AM_HID_SEL_DRIVEN) {\n        res->rid = v == AM_HID_SEL_MULTIPKT ? info.bad_rid : 0u;\n")], "assign", "the receiver's interface takes a slot"),
 ("M11", UP, [("            } else if (P.ps[i].dev == d1) {\n                w1 |= P.ps[i].sw;\n            }\n", "            } else if (P.ps[i].dev == d1) {\n                w1 |= P.ps[i].sw;\n            } else {\n                w0 |= P.ps[i].sw;\n            }\n")], "assign", "a third pad with no mouse summed into player 1"),
 ("M12", UP, [("        a2 = 0u;\n        t2 = 0u;\n", "        a2 = n >= 2u ? 1u : 0u;\n        t2 = a2 != 0u ? w1 : 0u;\n")], "assign", "player-2 frames sent while the mouse is mounted"),
 ("M13", UP, [("        t1 = all;                                        /* his D3 a", "        t1 = w0;                                         /* his D3 a")], "assign", "with the mouse mounted T1 = W(D0) instead of ALL"),
 ("M14a", UP, [(CASEX, CASEX_M)], "assign", "CASE X: SW1 before the 0x0A"),
 ("M14b", UP, [(CASEY, CASEY_M)], "assign", "CASE Y: SW1 before SW2"),
 ("M15", MOD, [(REL, "        expand_motion(m);\n")], "model", "the RELEASE field skipped"),
 ("M17", UP, [("        P.ps[p->pm - 1u].ord = 0u;                        /* R0578 (TP-7.2)", "        (void)0;                                          /* R0578 (TP-7.2)")], "assign", "ord not cleared at slot free"),
 ("M18", MOD, [("player 2's button 2 -> the first port's pin 9 (OR-ed with the right button) */\n        levels = (uint8_t)(levels & ~(uint8_t)(1u << ptr_y));",
                "player 2's button 2 -> the first port's pin 9 (OR-ed with the right button) */\n        levels = (uint8_t)(levels & ~(uint8_t)(1u << sw_y));")], "model", "player 2's button 2 on the pin index of port 1"),
 ("M19", MOD, [("player 2's button 1 -> PA6 + ptr_port (OR-ed with the left button) */\n        value = (uint8_t)(value & ~(uint8_t)(1u << (6u + m->ptr_port)));",
                "player 2's button 1 -> PA6 + ptr_port (OR-ed with the left button) */\n        value = (uint8_t)(value & ~(uint8_t)(1u << (6u + m->sw_port)));")], "model", "player 2's fire on PA7"),
 ("M20", UP, [("    if (P.p2_on != 0u) {                                  /* R0578 (TP-7.9)", "    if (0) {                                              /* R0578 (TP-7.9)")], "assign", "DEAD omits the 0x0A"),
 ("M21", UP, [("            P.pd_dirty = 1u;\n            P.px[PX_DEFER]++;\n", "            P.px[PX_DEFER]++;\n")], "assign", "a deferred reassignment dropped instead of kept dirty"),
 ("M22", UP, [(CASEY, CASEY_M)], "e2e", "CASE Y inverted: a device's word on both ports in a prefix (the real 16-byte drain)"),
 ("M23", CM, [("if(AMINDS_USB_PAD)\n    add_compile_definitions(AM_CORES_USB_PAD=1)", "if(AMINDS_USB_PAD)\n    add_compile_definitions(AM_CORES_USB_PAD2=1)\n    add_compile_definitions(AM_CORES_USB_PAD=1)")], "f77", "the macro used outside its option (the PAD2-OFF image gains it)"),
 ("M24", PK, [("#define AM_PKT_DEV_P2          0x08u   /* DEV_STATUS bit3 (with bit1): player 2     */\n",
               "#define AM_PKT_DEV_P2          0x08u   /* DEV_STATUS bit3 (with bit1): player 2     */\n__attribute__((weak)) const unsigned char am_pkt_p2_mask = 0x48u;\n")], "fw", "am_packet.h gains code"),
 ("M25", UP, [("    (void)usbh_pad_publish(sw, 0u);                       /* R0578 (TP-7.6 (a)): the reconcile */",
               "    { uint32_t q; for (q = 0u; q < AM_HID_MOUNT_SLOTS; q++) { if (q != k) { P.ps[q].sw = 0u; } } }\n    (void)usbh_pad_publish(sw, 0u);")], "assign", "the other pads' words cleared on a pad's report"),
 ("M26", UP, [("    if (!P.enabled || am_hid_mount_count(&P.mmnt) == 0u) {", "    if (!P.enabled) {")], "assign", "usbh_ptr_tick's early return loosened (the mouse's stat block runs with no mouse)"),
 ("M27", MOD, [("&& !m->ptr_present && m->p2 == AM_PTR_P2_OWNED", "&& m->p2 == AM_PTR_P2_OWNED")], "model", "the mouse-attach release unkeyed (a repeat releases)"),
 ("M28", UP, [("    if (kind == 3u || kind == 2u) {", "    if (kind == 3u) {")], "assign", "the last pad's unmount leaves p2_on set and unflagged"),
 ("M29", UP, [("    if (kind == 3u || kind == 2u) {\n        (void)usbh_pad_publish(PAD_NO_OWN, 0u);",
               "    if (kind == 2u) {\n        P.pd_dirty = 0u;\n        P.p2_on = 0u;\n        P.p2_sent = 0u;\n    } else if (kind == 3u) {\n        (void)usbh_pad_publish(PAD_NO_OWN, 0u);")], "assign", "the last pad's unmount clears pd_dirty and p2_on without the 0x0A"),
 ("M30", MOD, [("                    m->p2 = AM_PTR_P2_RELEASE;\n                }\n                m->sw2 = 0u;\n", "                    m->p2 = AM_PTR_P2_RELEASE;\n                }\n                m->sw2 = 0u;\n                m->sw = 0u;\n                m->sw_present = false;\n")], "model", "the model: 0x0A clears sw and sw_present"),
 ("M31", MOD, [("                    m->p2  = AM_PTR_P2_OWNED;\n                    m->sw2 = 0u;\n                }\n", "                    m->p2  = AM_PTR_P2_OWNED;\n                    m->sw2 = 0u;\n                }\n                m->sw_present = true;\n")], "model", "the model: 0x0B sets sw_present"),
 ("M32", MOD, [("        if ((ev.arg & 0x02u) != 0u && (ev.arg & AM_PTR_DEV_P2) != 0u) {\n", "        if ((ev.arg & 0x03u) == 0x02u && (ev.arg & AM_PTR_DEV_P2) == 0u) {\n            m->sw2 = 0u;\n            m->p2 = m->p2 == AM_PTR_P2_OWNED ? AM_PTR_P2_RELEASE : m->p2;\n        }\n        if ((ev.arg & 0x02u) != 0u && (ev.arg & AM_PTR_DEV_P2) != 0u) {\n")], "model", "the model: 0x02 changes sw2 and p2"),
 ("M33", DM, [("            m->sw2_wire = (uint8_t)(ev.arg & 0x3Fu);", "            m->sw2_wire = (uint8_t)(ev.arg & 0x3Fu); m->sw_wire = ev.arg;")], "menu", "the menu: a bit-6 SW writes sw_wire"),
 ("M34", DM, [("            if (cls == 2u) {\n                m->sw2_wire = 0u;\n", "            if (cls == 2u) {\n                m->sw2_wire = 0u;\n                m->sw_wire = 0u;\n")], "menu", "the menu: 0x0A clears sw_wire"),
 ("M35", DM, [("            } else if (cls == 1u) {\n                m->sw_wire = 0u;\n", "            } else if (cls == 1u) {\n                m->sw_wire = 0u;\n                m->sw2_wire = 0u;\n")], "menu", "the menu: 0x02 clears sw2_wire"),
 ("M36", PH, [("((arg & AM_PKT_DEV_SWITCH) == 0u) ? 0u :", "((arg & AM_PKT_DEV_SWITCH) == 0u && (arg & AM_PKT_DEV_P2) == 0u) ? 0u :")], "port", "a pointing DEV_STATUS with bit 3 indexed as class 2"),
 ("M37", PC, [("            uint8_t d = (uint8_t)(2u - cur->dev++);", "            uint8_t d = (uint8_t)(cur->dev++);")], "port", "the recovery scans the classes 0, 1, 2"),
 ("M38", UP, [("AM_PKT_LEN * (staged + nf)", "AM_PKT_LEN * nf")], "assign", "the reconcile's room test ignores staged"),
 ("M39", MOD, [(REL, "        expand_motion(m);\n        if (m->p2 == AM_PTR_P2_RELEASE) {\n            present_switch_on(m, m->ptr_port, 0u);\n        }\n")], "model", "the neutral word presented AFTER expand_motion"),
 ("M40", MOD, [("    if (m->p2 == AM_PTR_P2_OWNED) {\n        present_switch_on(m, m->ptr_port, m->sw2);\n", "    if (m->p2 == AM_PTR_P2_OWNED) {\n        expand_motion(m);\n        present_switch_on(m, m->ptr_port, m->sw2);\n")], "model", "expand_motion runs on ptr_port while OWNED"),
 ("M41", MOD, [("                if (m->p2 != AM_PTR_P2_OWNED) {\n                    m->p2  = AM_PTR_P2_OWNED;\n                    m->sw2 = 0u;\n                }\n", "                m->p2  = AM_PTR_P2_OWNED;\n                m->sw2 = 0u;\n")], "model", "an attach that clears sw2 while OWNED"),
 ("M43", UP, [("            P.pt[PT_MOUNT] += r.published != 0u ? 1u : 0u; /* TP-7.6 (f)", "            P.pt[PT_MOUNT] += r.published;                /* TP-7.6 (f)")], "assign", "PT_MOUNT advanced by the group's frame count"),
 ("M44", BR, [("#ifdef AM_CORES_USB_PAD2\n    emit_pointing(b, AM_PTR_EV_SW,  AM_PKT_SW_P2);", "#if 1\n    emit_pointing(b, AM_PTR_EV_SW,  AM_PKT_SW_P2);")], "offpp", "an unguarded edit that changes the macro-off preprocessed text"),
 ("M45a", CM, [("    string(APPEND _img_cfg \" usb-pad2=on\")      # R0578 (TP-3.4): after usb-pad=on, before disk=\n",
                "    string(APPEND _img_cfg \" usb-pad2=on\")      # R0578 (TP-3.4): after usb-pad=on, before disk=\n    # M45a: an edit after the cut, the declared patch not re-cut\n")], "usbh", "R0578_DECLARED's pin stale (the CMakeLists edited, not re-cut)"),
 ("M45b", "tests/check_component_observation.sh", [("our $TP_ON = 0;", "our $TP_ON = 0;   # M45b: the file edited, R0541_CCO_PIN not moved")], "barrier", "R0541_CCO_PIN stale after an edit of check_component_observation.sh"),
 ("M46", UP, [("        usbh_pad_order(p, ws);                            /* R0578 (TP-7.2): ranked from this mount;", "        P.p2_on = 0u; P.p2_sent = 0u;\n        usbh_pad_order(p, ws);                            /* R0578 (TP-7.2): ranked from this mount;")], "assign", "the first pad's mount resets p2_on and p2_sent"),
 ("M47", UP, [("            if (P.p2_on == 1u) {\n                P.p2_on = P2ON_UNKNOWN;", "            if (0) {\n                P.p2_on = P2ON_UNKNOWN;")], "assign", "the mouse's mount leaves p2_on = 1 (no UNKNOWN mark)"),
 ("M48a", UP, [("        if (a2 == 1u && P.p2_on != 1u) {", "        if (a2 == 1u && P.p2_on == 0u) {")], "assign", "UNKNOWN treated as 1 for A2 = 1 (no 0x0B)"),
 ("M48b", UP, [("            if (t2 != (P.p2_on == 0u ? 0u : (uint32_t)P2SENT_UNKNOWN)) {", "            if (t2 != 0u) {")], "assign", "after UNKNOWN, SW2 not forced (a zero word not resent)"),
 ("M49a", UP, [("        if (a2 == 0u && P.p2_on != 0u) {", "        if (a2 == 0u && P.p2_on == 1u) {")], "assign", "UNKNOWN read as 0 for A2 = 0 (the 0x0A not resent)"),
 ("M49b", UP, [("    if (a2 != (uint32_t)P.p2_on) {                       /* CASE X */", "    if ((a2 != 0u) != (P.p2_on != 0u)) {                 /* CASE X */"),
               ("    } else if (a2 == 1u && P.p2_on == 1u) {              /* CASE Y */", "    } else if (a2 != 0u && P.p2_on != 0u) {              /* CASE Y */")], "assign", "CASE Y selected by truthiness (UNKNOWN taken as 1)"),
 ("M50a", UP, [("        if (!P.pd_dirty) {\n            P.px[PX_FLUSH]++;", "        {\n            P.px[PX_FLUSH]++;")], "assign", "a re-deferring flush counts px_flush"),
 ("M50b", UP, [("        if (!P.pd_dirty) {\n            P.pd_dirty = 1u;\n            P.px[PX_DEFER]++;\n        }\n", "        P.pd_dirty = 1u;\n        P.px[PX_DEFER]++;\n")], "assign", "a deferral counts px_defer again while the flag is set"),
]
def want(mid):
    return not ONLY.strip() or (" %s " % mid) in ONLY
# ---------------------------------------------------------------- the host build of the scratch clone, once
rc, o = sh("cmake -B %s -S %s > %s/hb.cfg.log 2>&1" % (HB, S, W))
if rc: print("[FAIL] the scratch host configure (%s/hb.cfg.log)" % W); sys.exit(2)
rc, o = hb(["model", "hash", "assign", "e2e"])
if rc: print("[FAIL] the scratch host build: " + o[-800:]); sys.exit(2)
keys = []
for m in MUT:
    if want(m[0]) and m[3] not in keys: keys.append(m[3])
fail = 0
for k in keys:   # M0: every named test passes on the unmutated clone
    rc, o = test(k)
    print("M0    %-38s %s" % (NAME[k], "PASS" if rc == 0 else "FAIL rc=%d: %s" % (rc, o.strip().splitlines()[-1][:200] if o.strip() else "")))
    if rc: fail = 1
if fail: print("mutate_r0578: FAIL (M0: a named test fails on the unmutated tree)"); sys.exit(1)
res = {}
for mid, f, edits, k, what in MUT:
    if not want(mid): continue
    p = os.path.join(S, f); orig = open(p, encoding="utf-8", errors="surrogateescape").read(); s = orig; ok = True
    for a, b in edits:
        if s.count(a) != 1: ok = False; break
        s = s.replace(a, b)
    if not ok:
        res[mid] = "VACUOUS"; print("%-5s VACUOUS  %s: an anchor does not match exactly once in %s" % (mid, what, f)); fail = 1; continue
    open(p, "w", encoding="utf-8", errors="surrogateescape").write(s)
    try:
        rc, o = test(k)
    finally:
        open(p, "w", encoding="utf-8", errors="surrogateescape").write(orig)
    lines = [l for l in o.splitlines() if "FAIL" in l or "fail" in l] or o.strip().splitlines() or [""]
    if rc == 99: v = "ERROR"; fail = 1
    elif rc != 0: v = "KILLED"
    else: v = "SURVIVED"; fail = 1
    res[mid] = v
    print("%-5s %-8s %s - by %s%s" % (mid, v, what, NAME[k], (": " + lines[0].strip()[:220]) if v != "SURVIVED" else ""))
n = len(res); kd = sum(1 for v in res.values() if v == "KILLED")
print("mutate_r0578: %s (%d of %d killed; M16 withdrawn at rev 2, M42 never assigned)" % ("PASS" if not fail else "FAIL", kd, n))
sys.exit(1 if fail else 0)
PY
