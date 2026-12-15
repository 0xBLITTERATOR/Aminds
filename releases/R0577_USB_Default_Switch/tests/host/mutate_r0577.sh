#!/usr/bin/env bash
#
# mutate_r0577.sh - R0577's MUTANTS (ADR-0090 Amendment A6, ADR-0091 Amendment A2, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; specs/usb_default_switch.md revision 2b, DS-8.9, AT-1, AT-4):
# each a HAND-APPLIED, single anchored edit of ONE file of a scratch copy of the tree (the working tree's tracked files and this release's folder, copied once outside every work tree; the file restored after
# each mutant), each anchor matching exactly once (a plant-only pass first), and each required to be caught by ITS NAMED TEST, which is run on the scratch copy; M0 (no mutant) must pass every named test.
#   MD1   the chain broken: AMINDS_USB_KBD's default does not follow the effective AMINDS_USB_HOST                     - T-DEFAULT (check_default_switch.sh: rp row, S-TERMS)
#   MD2a  S's term NOT AMINDS_BOARD_HASH dropped                                                                        - T-DEFAULT (S-TERMS, S-CW; the H row cannot catch it: S's AMINDS_FLIP_CORE term
#                                                                                                                         already excludes every hash image, refusal (16) - a finding of Gate 3)
#   MD2b  S's term NOT AMINDS_CORE0_PROBE dropped                                                                       - T-DEFAULT (core0-probe row)
#   MD2c  S's term NOT AMINDS_USB_PROBE dropped                                                                         - T-DEFAULT (usb-probe row: R0568-1 refuses)
#   MD2d  S's term AMINDS_FLIP_CORE dropped                                                                             - T-DEFAULT (S-TERMS, S-CW; the C row cannot catch it: S's AMINDS_FLIP_CUT term already
#                                                                                                                         excludes C, whose cut defaults OFF with the core and is refused without it, (17) - a finding of Gate 3)
#   MD2e  S's term AMINDS_FLIP_CUT dropped                                                                              - T-DEFAULT (M-nocut row; S-CW)
#   MD3   R0568-2 left as it was (no cores-hash way out)                                                                - T-HU-REFUSALS (A1: H+U refused)
#   MD4   R0568-4 lifted without the keyboard condition                                                                 - T-HU-REFUSALS (F3: the host-only hash image configures)
#   MD5   R0572-1 kept                                                                                                  - T-DEFAULT (default row: the pair refused)
#   MD6   the RP2040 recipe's name r0577-f                                                                              - T-RP (check_rp_identity.sh (c): "1 byte(s) differ")
#   MD7   main.c's usb0_status_field() call missing                                                                     - T-HU-ELF (check_hu_elf.sh E7, on the H+U ELF built from the copy)
#   MD8a  the call outside AM_CORES_USB                                                                                 - T-ID (an OFF image - H, built from the copy - no longer builds or gains the symbol)
#   MD8b  the call moved by one line inside AM_CORES_USB (before vs_status())                                          - check_smp_barrier.sh B11 on R0577's pinned main.c layer (C-3)
#   MD9   T-DMA-BOX: usb_xhci.c programs one address out of usbh_dma (the DCBAA's PA from &usbh_dma[0] - 64)           - R0568's T-ENUM (test_usbh_enum against fake_xhc_u.c, run_usbh_golden.sh)
#   MD10  R0568-4's forced-wait term dropped                                                                            - T-HU-REFUSALS (F1: W+U configures)
#   MD11  usb0_status_field() reached from outside ks_on_status (a call planted in hal_wait_cb, the wait hook core 0 runs inside every UART wait) - check_usbh_structure.sh (g) on the H+U ELF
#   MD12  an AMINDS_* input added to the board CMakeLists without classification                                        - T-DEFAULT (S-CW)
#   The reader's MD-R1..MD-R3 are inject_s3.py's (tests/target/), not this runner's.
# Output: one line per mutant, KILLED / SURVIVED / VACUOUS (the anchor did not match exactly once) / ERROR; exit 0 iff M0 passes and every mutant is KILLED by its named test.
# Usage: bash mutate_r0577.sh [<repo root>] [--only "MD1 MD5 ..."]        (R0577_J = make jobs, default 3)
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${HERE}/../../../.." && pwd)"; [ $# -gt 0 ] && [ "${1#--}" = "$1" ] && { ROOT="$(cd "$1" && pwd)"; shift; }
ONLY=""; [ "${1:-}" = --only ] && ONLY=" $2 "
export PATH="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}:${PATH}"
export SOURCE_DATE_EPOCH=1795003200
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image: the scratch configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable is deleted.]
W="$(mktemp -d "${TMPDIR:-/tmp}/r0577_mut.XXXXXX")"; trap 'rm -rf "${W}"' EXIT
d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
S="${W}/t"; mkdir -p "${S}"
( cd "${ROOT}" && git ls-files -z | tar --null -T - -c 2>/dev/null ) | tar -x -C "${S}" || { echo "[FAIL] the scratch copy"; exit 2; }
cp -r "${ROOT}/releases/R0577_USB_Default_Switch/tests" "${S}/releases/R0577_USB_Default_Switch/"
echo "=== R0577 mutate_r0577.sh: the scratch copy ${S} of ${ROOT} ($(git -C "${ROOT}" rev-parse --short HEAD) + the working tree) ==="
exec python3 -I -B - "${S}" "${ROOT}" "${W}" "${ONLY}" "${R0577_J:-3}" <<'PY'
import os, re, shutil, subprocess, sys
S, ROOT, W, ONLY, J = sys.argv[1:6]
CM = "src/hal/rpi4/CMakeLists.txt"; MAIN = "src/hal/rpi4/main.c"; XH = "src/hal/rpi4/usb_xhci.c"
T = "releases/R0577_USB_Default_Switch/tests/host"
H = "-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON"
U4 = "-DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON"
env = dict(os.environ, TD_ROOT=S, RP_ROOT=S, HU_ROOT=S, BAR_ROOT=S, BAR_GIT=ROOT, TMPDIR=os.environ.get("TMPDIR", "/tmp"))
def sh(cmd, cwd=S, e=env):
    r = subprocess.run(cmd, shell=True, cwd=cwd, env=e, capture_output=True, text=True, errors="replace")
    return r.returncode, r.stdout + r.stderr
def build(name, args, tag):   # build the board image from the scratch copy; returns the build dir or None
    b = os.path.join(W, "b-" + tag); shutil.rmtree(b, ignore_errors=True)
    rc, o = sh("cmake -B %s -S %s/src/hal/rpi4 -DCMAKE_TOOLCHAIN_FILE=%s/tools/rpi4-baremetal.toolchain.cmake -DAMINDS_IMAGE_NAME=%s -DAMINDS_KICKSTART_ROM=ON %s > %s.cfg.log 2>&1 && nice -n 19 cmake --build %s -j%s > %s.build.log 2>&1"
               % (b, S, S, name, args, b, b, J, b))
    return b if rc == 0 else None
def rp_pair():   # the RP2040 build (unmutated copy) once: the OFF reference for T-HU-ELF
    global RPB
    if RPB is None: RPB = build("r0575-f", "-DAMINDS_DISK_IMAGE=Wb13_1.adf -DAMINDS_USB_HOST=OFF", "rp0")
    return RPB
RPB = None
# the killers: each returns (failed?, a short reason)
def k_default(rows):
    rc, o = sh("TD_ROWS='%s' bash %s/check_default_switch.sh" % (rows, T))
    f = [l.strip() for l in o.splitlines() if l.strip().startswith("[FAIL]")]
    return rc != 0 and bool(f), "; ".join(x[:110] for x in f[:3]) or o[-200:]
def k_huref(row):
    rc, o = sh("bash %s/check_hu_refusals.sh %s" % (T, S))
    f = [l.strip() for l in o.splitlines() if l.strip().startswith("[FAIL] %s " % row)]
    return rc != 0 and bool(f), "; ".join(x[:140] for x in f) or ("rc %d, the row %s did not fail" % (rc, row))
def k_rp():
    rc, o = sh("RP_NAME=r0577-f bash %s/check_rp_identity.sh" % T)
    f = [l.strip() for l in o.splitlines() if l.strip().startswith("[FAIL] (c)")]
    return rc != 0 and bool(f) and "1 byte(s) differ" in f[0], (f[0][:200] if f else o[-200:])
def k_huelf(rowname):
    b = build("r0577-h", "-DAMINDS_DISK_IMAGE=Wb13_Shell_R0573.adf %s %s" % (H, U4), "hu")
    if b is None: return True, "the H+U image no longer builds from the mutated copy (%s)" % open(os.path.join(W, "b-hu.build.log"), errors="replace").read()[-160:].replace("\n", " ")
    rp = rp_pair()
    if rp is None: return False, "ERROR: the RP2040 reference did not build"
    rc, o = sh("bash %s/check_hu_elf.sh %s %s/aminds_rpi4_boot.elf" % (T, b, rp))
    f = [l.strip() for l in o.splitlines() if l.strip().startswith("[FAIL] %s:" % rowname)]
    return rc != 0 and bool(f), "; ".join(x[:200] for x in f) or ("rc %d, %s did not fail" % (rc, rowname))
def k_tid_off():
    b = build("r0577-tid-h", "-DAMINDS_DISK_IMAGE=Wb13_1.adf %s" % H, "offh")
    if b is None:
        log = open(os.path.join(W, "b-offh.build.log"), errors="replace").read()
        m = re.search(r"[^\n]*(undefined reference|error)[^\n]*", log)
        return True, "T-ID's H (an OFF image) does not build from the mutated copy: %s" % (m.group(0)[:160] if m else log[-160:])
    rc, o = sh("aarch64-none-elf-nm %s/aminds_rpi4_boot.elf | grep -c ' usb0_status_field$'" % b)
    return o.strip() not in ("", "0"), "the OFF image H holds usb0_status_field: %s" % o.strip()
def k_b11():
    rc, o = sh("bash tests/check_smp_barrier.sh")
    f = [l.strip() for l in o.splitlines() if l.strip().startswith("[FAIL] B11")]
    return bool(f), (f[0][:200] if f else "B11 did not fail (rc %d)" % rc)
def k_enum():
    b = os.path.join(W, "enum"); os.makedirs(b, exist_ok=True)
    t = "releases/R0568_USB_Enumeration/tests/host"
    rc, o = sh("cc -O1 -DUSBH_HOST_FAKE=1 -Isrc/hal/rpi4 -I%s -o %s/test_usbh_enum %s/test_usbh_enum.c %s/fake_xhc_u.c %s/fake_hub_u.c %s/fake_dev_u.c src/hal/rpi4/usb_worker.c src/hal/rpi4/usb_xhci.c src/hal/rpi4/usb_enum.c src/hal/rpi4/usb_hub.c"
               % (t, b, t, t, t, t))
    if rc != 0: return False, "ERROR: test_usbh_enum does not compile: " + o[-200:]
    rc, o = sh("bash %s/run_usbh_golden.sh %s/test_usbh_enum %s/golden" % (t, b, t))
    vio = re.findall(r"[^\n]*outside usbh_dma[^\n]*", o)
    return rc != 0, ("T-ENUM exits %d; %s" % (rc, (vio[0][:160] if vio else o.strip().splitlines()[-1][:160] if o.strip() else "")))
MUT = [
 ("MD1", CM, "if(_aminds_usb_default AND AMINDS_USB_HOST)\n", "if(_aminds_usb_default)\n", "T-DEFAULT", lambda: k_default("S-TERMS rp")),
 ("MD2a", CM, " AND NOT AMINDS_BOARD_HASH AND NOT AMINDS_CORE0_PROBE AND NOT AMINDS_USB_PROBE)", " AND NOT AMINDS_CORE0_PROBE AND NOT AMINDS_USB_PROBE)", "T-DEFAULT (S-TERMS, S-CW)", lambda: k_default("S-TERMS S-CW H")),
 ("MD2b", CM, " AND NOT AMINDS_BOARD_HASH AND NOT AMINDS_CORE0_PROBE AND NOT AMINDS_USB_PROBE)", " AND NOT AMINDS_BOARD_HASH AND NOT AMINDS_USB_PROBE)", "T-DEFAULT (core0-probe row)", lambda: k_default("core0-probe")),
 ("MD2c", CM, " AND NOT AMINDS_BOARD_HASH AND NOT AMINDS_CORE0_PROBE AND NOT AMINDS_USB_PROBE)", " AND NOT AMINDS_BOARD_HASH AND NOT AMINDS_CORE0_PROBE)", "T-DEFAULT (usb-probe row)", lambda: k_default("usb-probe")),
 ("MD2d", CM, 'STREQUAL "default" AND AMINDS_FLIP_CORE AND AMINDS_FLIP_CUT AND NOT', 'STREQUAL "default" AND AMINDS_FLIP_CUT AND NOT', "T-DEFAULT (S-TERMS, S-CW; C-preflip)", lambda: k_default("S-TERMS S-CW C-preflip")),
 ("MD2e", CM, 'STREQUAL "default" AND AMINDS_FLIP_CORE AND AMINDS_FLIP_CUT AND NOT', 'STREQUAL "default" AND AMINDS_FLIP_CORE AND NOT', "T-DEFAULT (M-nocut row, S-CW)", lambda: k_default("M-nocut S-CW")),
 ("MD3", CM, "if(AMINDS_USB_HOST AND NOT AMINDS_FLIP_CORE AND NOT (AMINDS_BOARD_HASH AND AMINDS_SMP_CORES))", "if(AMINDS_USB_HOST AND NOT AMINDS_FLIP_CORE)", "T-HU-REFUSALS (A1)", lambda: k_huref("A1")),
 ("MD4", CM, "if(AMINDS_USB_HOST AND AMINDS_BOARD_HASH AND (NOT AMINDS_USB_KBD OR AMINDS_CORES_FORCE_WAIT))", "if(AMINDS_USB_HOST AND AMINDS_BOARD_HASH AND AMINDS_CORES_FORCE_WAIT)", "T-HU-REFUSALS (F3)", lambda: k_huref("F3")),
 ("MD5", CM, "# R0568 (ADR-0090 D2.2; spec 2): the USB host's refusals,", 'if(AMINDS_EXT_DRIVES AND AMINDS_USB_HOST)\n    message(FATAL_ERROR "R0572: AMINDS_EXT_DRIVES=ON with AMINDS_USB_HOST=ON is refused until an image carrying both is planned (ADR-0086 A3.11, R-XD-USBXD) - type -DAMINDS_EXT_DRIVES=OFF or -DAMINDS_USB_HOST=OFF.")\nendif()\n# R0568 (ADR-0090 D2.2; spec 2): the USB host\'s refusals,', "T-DEFAULT (default row)", lambda: k_default("default")),
 ("MD6", None, None, None, "T-RP (c)", k_rp),
 ("MD7", MAIN, "    vs_status();            /* R0510-B */\n#ifdef AM_CORES_USB\n    usb0_status_field();", "    vs_status();            /* R0510-B */\n#ifdef AM_CORES_USB\n    (void)0;", "T-HU-ELF (E7)", lambda: k_huelf("E7")),
 ("MD8a", MAIN, "    vs_status();            /* R0510-B */\n#ifdef AM_CORES_USB\n    usb0_status_field();    /* R0577", "    vs_status();            /* R0510-B */\n    usb0_status_field();\n#ifdef AM_CORES_USB\n    /* R0577", "T-ID (an OFF image)", k_tid_off),
 ("MD8b", MAIN, "    vs_status();            /* R0510-B */\n#ifdef AM_CORES_USB\n    usb0_status_field();    /* R0577", "#ifdef AM_CORES_USB\n    usb0_status_field();\n#endif\n    vs_status();            /* R0510-B */\n#ifdef AM_CORES_USB\n    /* R0577", "check_smp_barrier.sh B11", k_b11),
 ("MD9", XH, "    pa = usbh_hw_pa(&usbh_dma[0]);", "    pa = usbh_hw_pa(&usbh_dma[0] - 64);", "R0568 T-ENUM (T-DMA-BOX)", k_enum),
 ("MD10", CM, "if(AMINDS_USB_HOST AND AMINDS_BOARD_HASH AND (NOT AMINDS_USB_KBD OR AMINDS_CORES_FORCE_WAIT))", "if(AMINDS_USB_HOST AND AMINDS_BOARD_HASH AND NOT AMINDS_USB_KBD)", "T-HU-REFUSALS (F1)", lambda: k_huref("F1")),
 ("MD11", MAIN, "    kbd_input_poll();       /* R0474: and drain the UART, for the same reason */\n}", "    kbd_input_poll();       /* R0474: and drain the UART, for the same reason */\n#ifdef AM_CORES_USB\n    usb0_status_field();\n#endif\n}", "check_usbh_structure.sh (g) on the H+U ELF (T-HU-ELF E5)", lambda: k_huelf("E5")),
 ("MD12", CM, "option(AMINDS_FLIP_CAL ", 'option(AMINDS_R0577_MUTANT "an unclassified input" OFF)\noption(AMINDS_FLIP_CAL ', "T-DEFAULT (S-CW)", lambda: k_default("S-CW")),
]
def run_set(ids): return [m for m in MUT if not ONLY.strip() or m[0] in ONLY.split()]
sel = run_set(MUT)
# the plant-only pass
vac = []
for mid, f, old, new, killer, fn in sel:
    if f is None: continue
    n = open(os.path.join(S, f), encoding="utf-8").read().count(old)
    if n != 1: vac.append((mid, n))
print("plant-only pass: %d mutants, %d anchors matching exactly once%s" % (len(sel), len([m for m in sel if m[1]]) - len(vac), ("; VACUOUS %s" % vac) if vac else ""))
# M0: every named killer passes on the unmutated copy
m0 = []
for name, cmd in (("T-DEFAULT", "bash %s/check_default_switch.sh" % T), ("T-HU-REFUSALS", "bash %s/check_hu_refusals.sh %s" % (T, S)), ("B11", "bash tests/check_smp_barrier.sh")):
    rc, o = sh(cmd); m0.append((name, rc))
rp = rp_pair()
m0.append(("RP2040 reference build", 0 if rp else 1))
b = build("r0577-h", "-DAMINDS_DISK_IMAGE=Wb13_Shell_R0573.adf %s %s" % (H, U4), "hu0")
rc, o = sh("bash %s/check_hu_elf.sh %s %s/aminds_rpi4_boot.elf" % (T, b, rp)) if (b and rp) else (1, "")
m0.append(("T-HU-ELF", rc))
rc, o = sh("RP_NAME=r0575-f bash %s/check_rp_identity.sh" % T); m0.append(("T-RP", rc))
ok0 = all(rc == 0 for _, rc in m0)
print("M0 (no mutant): %s - %s" % ("PASS" if ok0 else "FAIL", ", ".join("%s rc %d" % x for x in m0)))
killed = surv = err = 0
for mid, f, old, new, killer, fn in sel:
    if (mid, 1) != (mid, 1) or any(v[0] == mid for v in vac):
        print("VACUOUS  %-5s the anchor does not match exactly once in %s" % (mid, f)); err += 1; continue
    p = os.path.join(S, f) if f else None
    keep = open(p, encoding="utf-8").read() if p else None
    try:
        if p: open(p, "w", encoding="utf-8").write(keep.replace(old, new, 1))
        dead, why = fn()
    except Exception as e:
        dead, why = None, "ERROR %r" % e
    finally:
        if p: open(p, "w", encoding="utf-8").write(keep)
    if dead is None or why.startswith("ERROR"): print("ERROR    %-5s %s: %s" % (mid, killer, why)); err += 1
    elif dead: print("KILLED   %-5s by %s: %s" % (mid, killer, why)); killed += 1
    else: print("SURVIVED %-5s %s did not catch it: %s" % (mid, killer, why)); surv += 1
print("mutate_r0577: %d mutants, %d KILLED, %d SURVIVED, %d VACUOUS/ERROR; M0 %s" % (len(sel), killed, surv, err, "PASS" if ok0 else "FAIL"))
sys.exit(0 if ok0 and surv == 0 and err == 0 else 1)
PY
