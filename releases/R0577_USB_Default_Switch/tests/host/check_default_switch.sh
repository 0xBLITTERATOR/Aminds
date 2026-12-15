#!/usr/bin/env bash
# [Amended by ADR-0097 (R0592): the ROM is on the card, not in the image. The configure takes -DAMINDS_KICKSTART_ROM=ON; the ROM variable, its default path and its "required / not present" precondition are deleted: no configure needs the file.]
#
# check_default_switch.sh - R0577 T-DEFAULT (ADR-0090 Amendment A6.1, ADR-0091 Amendment A2, RATIFIED by Francesco 2026-12-01, "a: ratifico (Recommended)"; specs/usb_default_switch.md revision 2b,
# DS-3.1..3.9, DS-8.1, AT-1): THE COMPUTED DEFAULTS OF THE FOUR USB OPTIONS AND THE DRIVES' DEFAULT WITHOUT ITS HOST TERM.
#   S-TERMS  the text: src/hal/rpi4/CMakeLists.txt computes `_aminds_usb_default` (OFF before the if) from exactly the EIGHTEEN terms of DS-3.1 in that order (the drives' thirteen with AMINDS_FLIP_CORE and
#            AMINDS_FLIP_CUT after the layout, then NOT AMINDS_BOARD_HASH, NOT AMINDS_CORE0_PROBE, NOT AMINDS_USB_PROBE); the chain of DS-3.3 (KBD iff S and the effective HOST, PTR iff S and KBD, PAD iff S and
#            PTR); each option takes its variable; the four blocks sit after AMINDS_FLIP_CUT's and AMINDS_USB_PROBE's declarations and above the freeze of `_img_cfg` (DS-3.4); R0572-1 is gone (DS-3.6)
#   S-CW     the closed world of S (DS-3.9, check_cores_default.sh CD7's form): every AMINDS_* configuration input of the file (option(), set(... CACHE), `if(NOT X) set(X`) is one of S's terms (read from
#            the condition itself) or in the named exemption list below with its reason; no stale exemption; no term that is not an input
#   M1..Mn   the matrix of DS-3.3, DS-3.5 and DS-8.1 (a)-(e), configured and never built, each in a fresh scratch directory outside every work tree: the rc, the four USB configure witnesses of DS-3.7
#            (`R0568 usb host: ON`, `R0573 usb kbd: ON`, `R0574 usb ptr: ON`, `R0576 usb pad: ON`), `R0572 ext drives:`, the banner's usb-* and ext-drives tokens, and for a refusal its message and
#            exactly one `CMake Error`
#   STALE    the stale directory (N-6): a directory configured with -DAMINDS_USB_HOST=OFF and reconfigured with no option keeps the host absent; and a directory first configured without the ROM
#            and reconfigured with it keeps the host absent (the value first computed stays)
# Environment: TD_ROOT (the tree to check; default this repository), AMINDS_KICKSTART_ROM, RPI4_TOOLCHAIN_BIN, TD_ROWS (a space-separated subset of row labels, for the mutation runner).
# Usage: bash check_default_switch.sh            exit 0 iff every row holds
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "${TD_ROOT:-${HERE}/../../../..}" && pwd)"
TCB="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCB}:${PATH}"
CML="${ROOT}/src/hal/rpi4/CMakeLists.txt"
TCF="${ROOT}/tools/rpi4-baremetal.toolchain.cmake"
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not on PATH"; exit 2; }
FAIL=0
rule() { if [ "$2" = ok ]; then echo "  [PASS] $1: $3"; else echo "  [FAIL] $1: $3"; FAIL=1; fi; }
X="$(mktemp -d "${TMPDIR:-/tmp}/r0577_tdef.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
want_row() { [ -z "${TD_ROWS:-}" ] && return 0; case " ${TD_ROWS} " in *" $1 "*) return 0;; esac; return 1; }
echo "=== R0577 check_default_switch.sh: the computed defaults of the four USB options (ADR-0090 A6.1, ADR-0091 A2; spec DS-3, DS-8.1) ==="

# ---------------------------------------------------------------- S-TERMS, S-CW
python3 -I -B - "${CML}" > "${X}/s.out" 2>&1 <<'PY'
import re, sys
t = open(sys.argv[1], encoding="utf-8").read()
out = []
# S-TERMS
bad = []
m = re.search(r'^set\(_aminds_usb_default OFF\)\nif\((.*?)\)\n    set\(_aminds_usb_default ON\)\nendif\(\)\n', t, re.S | re.M)
WANT = ["AMINDS_KICKSTART_ROM", 'AMINDS_LAYOUT STREQUAL "default"', "AMINDS_FLIP_CORE", "AMINDS_FLIP_CUT", "NOT AMINDS_FLIP_CAL", "NOT AMINDS_SMP_BARRIER", "NOT AMINDS_SMP_FAULT_TEST",
        "NOT AMINDS_SUBSTRATE_PROBE", "NOT AMINDS_ENGINE_PROFILE", "NOT AMINDS_VSYNC_ALIGN", "NOT AMINDS_CORES_K", "NOT AMINDS_CORES_FORCE_WAIT", "NOT AMINDS_NO_MUSIC",
        "NOT AMINDS_BRINGUP_STAGES", "NOT AMINDS_VSYNC_PROBE", "NOT AMINDS_BOARD_HASH", "NOT AMINDS_CORE0_PROBE", "NOT AMINDS_USB_PROBE"]
if not m:
    bad.append("the block `set(_aminds_usb_default OFF)` / if(...) / set ON / endif() is not found")
    cond_start = -1
else:
    terms = re.split(r'\s+AND\s+', re.sub(r'\s+', ' ', m.group(1)).strip())
    if terms != WANT:
        bad.append("the terms are %r, want the eighteen of DS-3.1 %r" % (terms, WANT))
    cond_start = m.start()
CHAIN = [("AMINDS_USB_HOST", "_aminds_usb_default", None),
         ("AMINDS_USB_KBD", "_aminds_usb_kbd_default", "_aminds_usb_default AND AMINDS_USB_HOST"),
         ("AMINDS_USB_PTR", "_aminds_usb_ptr_default", "_aminds_usb_default AND AMINDS_USB_KBD"),
         ("AMINDS_USB_PAD", "_aminds_usb_pad_default", "_aminds_usb_default AND AMINDS_USB_PTR")]
pos = {}
for opt, var, cond in CHAIN:
    decl = [x.start() for x in re.finditer(r'^option\(%s ' % opt, t, re.M)]
    if len(decl) != 1:
        bad.append("%d declarations of %s, want 1" % (len(decl), opt)); continue
    line = t[decl[0]:].split("\n", 1)[0]
    if not line.endswith(" ${%s})" % var):
        bad.append("%s does not take ${%s}" % (opt, var))
    pos[opt] = decl[0]
    if cond:
        mm = re.search(r'^set\(%s OFF\)\nif\(%s\)\n    set\(%s ON\)\nendif\(\)\n' % (re.escape(var), re.escape(cond), re.escape(var)), t, re.M)
        if not mm: bad.append("the chain block of %s (OFF, if(%s), ON) is not found" % (opt, cond))
        elif mm.start() > decl[0]: bad.append("%s's block is below its option" % opt)
freeze = t.find("add_compile_definitions(\n    AMINDS_IMAGE_NAME=")
for o in ("AMINDS_FLIP_CUT", "AMINDS_USB_PROBE", "AMINDS_FLIP_CORE"):
    dd = [x.start() for x in re.finditer(r'^option\(%s ' % o, t, re.M)]
    if len(dd) != 1 or cond_start < 0 or dd[0] > cond_start:
        bad.append("S is not below %s's declaration (S reads its effective value, DS-3.4)" % o)
if pos and (freeze < 0 or max(pos.values()) > freeze):
    bad.append("an option of the four is below the freeze of _img_cfg (DS-3.4)")
if re.search(r'^if\(AMINDS_EXT_DRIVES AND AMINDS_USB_HOST\)', t, re.M) or "R0572: AMINDS_EXT_DRIVES=ON with AMINDS_USB_HOST=ON is refused" in t:
    bad.append("R0572-1 is still in the file (DS-3.6: deleted)")
mx = re.search(r'set\(_aminds_xd_default OFF\)\nif\((.*?)\)\n', t, re.S)
if not mx or "AMINDS_USB_HOST" in mx.group(1):
    bad.append("the drives' default still names AMINDS_USB_HOST (DS-3.6)")
out.append(("S-TERMS", "FAIL" if bad else "OK", "; ".join(bad) if bad else "the eighteen terms of DS-3.1 in order, the variable OFF before the if; the chain HOST <- S, KBD <- S AND HOST, PTR <- S AND KBD, PAD <- S AND PTR, each option on its variable; below the declarations of AMINDS_FLIP_CORE, AMINDS_FLIP_CUT and AMINDS_USB_PROBE and above the freeze of _img_cfg; R0572-1 gone; the drives' default names no host"))
# S-CW
bad = []
EXEMPT = {   # DS-3.9: the named exemption list, each with its reason (a new input is added here only with a reason)
    "AMINDS_USB_HOST": "the option itself: its default is what S computes (DS-3.1)",
    "AMINDS_USB_KBD": "the chain (DS-3.3): its default is S AND the effective AMINDS_USB_HOST",
    "AMINDS_USB_PTR": "the chain (DS-3.3): its default is S AND the effective AMINDS_USB_KBD",
    "AMINDS_USB_PAD": "the chain (DS-3.3): its default is S AND the effective AMINDS_USB_PTR",
    # [Annotated by ADR-0090 A7 (R0578), RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)"; specs/usb_two_players.txt revision 4, TP-3.1, TP-3.8 (e): amended by name, the R0578 Gate 3 record]
    "AMINDS_USB_PAD2": "R0578's chain link (TP-3.1): its default is S AND the effective AMINDS_USB_PAD; a typed OFF gives R0577's shipped image",
    # [Amended by ADR-0094 (R0583), RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)"; D3, D4.2: amended by name, found by R0583 Gate 3's development pass over the verify recipe]
    "AMINDS_SIMD_NEON": "R0583's machine-build option (ADR-0094 D3, D4.2): its default is computed from AMINDS_SMP (NEON in every AMINDS_SMP image), ON refused without AMINDS_SMP; S does not read it and it reads no term of S",
    # [Amended by ADR-0095 (R0589), RATIFIED by Francesco 2026-12-14, "a: ratifico (Recommended)"; D1, D6: amended by name at R0589's Gate 3, 2026-12-14]
    "AMINDS_UNPACED": "R0589's instrument (ADR-0095 D1, D6), ADDED to the shipped configuration, not a deny term: OFF by default, refused unless every other input is at its shipped value and S is ON (one closed-world refusal); S does not read it and it reads S only to refuse",
    "AMINDS_SMP": "it reaches S through the term AMINDS_FLIP_CORE, whose default needs the cores default (which needs AMINDS_SMP) and the effective AMINDS_SMP_CORES; a typed OFF makes AMINDS_FLIP_CORE OFF, so S OFF",
    "AMINDS_SMP_CORES": "it reaches S through the term AMINDS_FLIP_CORE, whose default needs the effective AMINDS_SMP_CORES; a typed OFF makes AMINDS_FLIP_CORE OFF, so S OFF",
    "AMINDS_DISK_MENU": "a FEATURE option of the shipped configuration, not a deny term (DS-3.2): a typed OFF is a delta of the shipped image, which since P6 carries USB (DS-3.5); the flip core's and the drives' own defaults treat it the same way",
    "AMINDS_EXT_DRIVES": "a FEATURE option of the shipped configuration, not a deny term (DS-3.2): a typed OFF is a delta of the shipped image, which since P6 carries USB (DS-3.5); the flip core's and the drives' own defaults treat it the same way",
    "AMINDS_CORES_K_ALLP": "a dependent option of AMINDS_CORES_K, a term, so it cannot be on where S is (as CD7 says of it)",
    "AMINDS_CORES_K_PROBE": "a dependent option of AMINDS_CORES_K_ALLP and so of AMINDS_CORES_K, a term, so it cannot be on where S is (as CD7 says of it)",
    "AMINDS_IMAGE_NAME": "a name string in the image (CD7's reason)",
    "AMINDS_DISK_IMAGE": "a name string in the image, the diskette's file name (CD7's reason)",
    "AMINDS_VSYNC_LEAD_US": "a parameter read only with the term AMINDS_VSYNC_ALIGN, which forces OFF (CD7's reason)",
    "AMINDS_SUBSTRATE_PROBE_SKIP": "a parameter of the term AMINDS_SUBSTRATE_PROBE, which forces OFF (CD7's reason)",
}
if not m:
    bad.append("the condition of `_aminds_usb_default` is not in the file")
    terms = set()
else:
    terms = set(re.findall(r"AMINDS_[A-Z0-9_]+", m.group(1)))
inputs = set(re.findall(r"^\s*option\((AMINDS_[A-Z0-9_]+)\b", t, re.M))
inputs |= set(re.findall(r"^\s*set\((AMINDS_[A-Z0-9_]+)\s[^\n]*?\bCACHE\b", t, re.M))
inputs |= set(re.findall(r"if\(NOT (AMINDS_[A-Z0-9_]+)\)\s*\n\s*set\(\1\s", t))
unclassified = sorted(inputs - terms - set(EXEMPT))
stale = sorted(n for n in EXEMPT if n not in inputs)
termsgone = sorted(x for x in terms if x not in inputs)
both = sorted(set(EXEMPT) & terms)
if unclassified: bad.append("configuration input(s) that are neither a term of S nor exempt: %s (add the term, or the name with its reason to the exemption list)" % unclassified)
if stale: bad.append("exempt name(s) that are no longer inputs of the file (no stale exemptions): %s" % stale)
if termsgone: bad.append("term(s) of S that are not inputs of the file: %s" % termsgone)
if both: bad.append("name(s) both a term and exempt: %s" % both)
out.append(("S-CW", "FAIL" if bad else "OK", "; ".join(bad) if bad else "%d AMINDS_* configuration inputs: the %d terms of S read from its condition, the %d exempt (%s) with their reasons; none unclassified, none stale" % (len(inputs), len(terms), len(EXEMPT), ", ".join(sorted(EXEMPT)))))
for r in out: print("\t".join(r))
PY
while IFS=$'\t' read -r lab st txt; do
    want_row "${lab}" || continue
    if [ "${st}" = OK ]; then rule "${lab}" ok "${txt}"; else rule "${lab}" bad "${txt}"; fi
done < "${X}/s.out"
grep -qP '^S-(TERMS|CW)\t' "${X}/s.out" || { rule S-TERMS bad "the text check did not run: $(head -3 "${X}/s.out")"; }

# ---------------------------------------------------------------- the matrix
cfg() {   # cfg <dir> <args...>: configure only into ${X}/b-<dir>; sets RC, LOG
    LOG="${X}/b-$1.log"; local dd="${X}/b-$1"; shift
    cmake -B "${dd}" -S "${ROOT}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${TCF}" -DAMINDS_IMAGE_NAME=r0577-tdef -DAMINDS_DISK_IMAGE=Wb13_1.adf "$@" > "${LOG}" 2>&1; RC=$?
}
state() {   # the observed USB/drives state of ${LOG}: e.g. "rc=0 usb=1111 xd=ON tok=1111x"
    local u="" w tok="" b
    for w in "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON"; do grep -qF -- "-- ${w}" "${LOG}" && u="${u}1" || u="${u}0"; done
    b="$(grep -m1 'R0460 image name' "${LOG}")"
    for w in " usb-host=on" " usb-kbd=on" " usb-ptr=on" " usb-pad=on" " ext-drives=on"; do printf '%s' "${b}" | grep -qF -- "${w}" && tok="${tok}1" || tok="${tok}0"; done
    echo "rc=${RC} usb=${u} xd=$(grep -m1 -oE 'R0572 ext drives: [A-Z]+' "${LOG}" | sed 's/.*: //') tok=${tok}"
}
R="-DAMINDS_KICKSTART_ROM=ON"
NROW=0; NBAD=0; BADL=""
row() {   # row <label> <expected: USB bits (host kbd ptr pad) | REFUSED:<message>> <expected drives ON|OFF|-> <args...>
    local lab="$1" exp="$2" xd="$3"; shift 3
    want_row "${lab}" || return 0
    NROW=$((NROW + 1)); cfg "${lab}" "$@"
    local got; got="$(state)"
    case "${exp}" in
        REFUSED:*)
            local msg="${exp#REFUSED:}" ne; ne="$(grep -c 'CMake Error' "${LOG}")"
            if [ "${RC}" -ne 0 ] && tr '\n' ' ' < "${LOG}" | sed 's/  */ /g' | grep -qF -- "${msg}" && [ "${ne}" = 1 ]; then echo "  [PASS] ${lab}: refused with '${msg:0:90}' (one CMake Error)"
            else echo "  [FAIL] ${lab}: want the refusal '${msg:0:90}' and one CMake Error; got ${got}, ${ne} CMake Error(s): $(grep -A2 -m1 'CMake Error' "${LOG}" | tail -1 | cut -c1-140)"; NBAD=$((NBAD + 1)); FAIL=1; fi;;
        *)
            local wtok="${exp}"; [ "${xd}" = ON ] && wtok="${wtok}1" || wtok="${wtok}0"
            local want="rc=0 usb=${exp} xd=${xd} tok=${wtok}"
            if [ "${got}" = "${want}" ]; then echo "  [PASS] ${lab}: ${got} (host kbd ptr pad; drives; banner usb-host usb-kbd usb-ptr usb-pad ext-drives)"
            else echo "  [FAIL] ${lab}: got ${got}, want ${want}$( [ "${RC}" -ne 0 ] && echo "; $(grep -A2 -m1 'CMake Error' "${LOG}" | tail -1 | cut -c1-140)")"; NBAD=$((NBAD + 1)); FAIL=1; fi;;
    esac
}
H="-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON"
echo "--- the pair: the default configure of the shipped configuration and its spellings (DS-3.5, AT-1)"
row default                1111 ON  "${R}"
row default-xd-typed       1111 ON  "${R}" -DAMINDS_EXT_DRIVES=ON
row four-typed-on          1111 ON  "${R}" -DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON
row spelled-smp-cores      1111 ON  "${R}" -DAMINDS_SMP_CORES=ON
row spelled-flip-core      1111 ON  "${R}" -DAMINDS_FLIP_CORE=ON
row spelled-flip-cut       1111 ON  "${R}" -DAMINDS_FLIP_CUT=ON
row spelled-smp            1111 ON  "${R}" -DAMINDS_SMP=ON
row spelled-all            1111 ON  "${R}" -DAMINDS_SMP=ON -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=ON
row spelled-vsync-off      1111 ON  "${R}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF
echo "--- the chain (DS-3.3) and the RP2040 image (DS-4.1)"
row rp2040                 0000 ON  "${R}" -DAMINDS_USB_HOST=OFF
row kbd-off                1000 ON  "${R}" -DAMINDS_USB_KBD=OFF
row ptr-off                1100 ON  "${R}" -DAMINDS_USB_PTR=OFF
row pad-off                1110 ON  "${R}" -DAMINDS_USB_PAD=OFF
row chain-kbd-no-host      "REFUSED:R0573: AMINDS_USB_KBD=ON needs AMINDS_USB_HOST=ON"  -  "${R}" -DAMINDS_USB_HOST=OFF -DAMINDS_USB_KBD=ON
row chain-ptr-no-kbd       "REFUSED:R0574: AMINDS_USB_PTR=ON needs AMINDS_USB_KBD=ON"   -  "${R}" -DAMINDS_USB_KBD=OFF -DAMINDS_USB_PTR=ON
row chain-pad-no-ptr       "REFUSED:R0576: AMINDS_USB_PAD=ON needs AMINDS_USB_PTR=ON"   -  "${R}" -DAMINDS_USB_PTR=OFF -DAMINDS_USB_PAD=ON
echo "--- the spellings that now carry USB, and their UART forms (DS-3.5, DS-8.1 (b))"
row menu-off               1111 ON  "${R}" -DAMINDS_DISK_MENU=OFF
row menu-off-uart          0000 ON  "${R}" -DAMINDS_DISK_MENU=OFF -DAMINDS_USB_HOST=OFF
row xd-off                 1111 OFF "${R}" -DAMINDS_EXT_DRIVES=OFF
row xd-off-uart            0000 OFF "${R}" -DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF
echo "--- every image S excludes: no USB, what it was (DS-3.2, DS-3.5, DS-8.1 (c))"
row H                      0000 ON  "${R}" ${H}
row W                      0000 OFF "${R}" ${H} -DAMINDS_CORES_FORCE_WAIT=ON
row K                      0000 OFF "${R}" -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON
row core0-probe            0000 ON  "${R}" -DAMINDS_CORE0_PROBE=ON
row usb-probe              0000 ON  "${R}" -DAMINDS_USB_PROBE=ON
row C-preflip              0000 ON  "${R}" -DAMINDS_FLIP_CORE=OFF
row M-nocut                0000 ON  "${R}" -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF
row G-nocut-sota           0000 ON  "${R}" -DAMINDS_FLIP_CUT=OFF -DAMINDS_VSYNC_PROBE=OFF
row cores-off              0000 ON  "${R}" -DAMINDS_SMP_CORES=OFF
row bootstrap-no-rom       0000 OFF
row smp-off-no-rom         0000 OFF -DAMINDS_SMP=OFF
row calibration            0000 OFF -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON -DAMINDS_SMP=ON
row layout-pin             0000 OFF "${R}" -DAMINDS_LAYOUT=pin
row layout-align64         0000 OFF "${R}" -DAMINDS_LAYOUT=align64
row smp-barrier            0000 OFF "${R}" -DAMINDS_SMP_BARRIER=ON
row smp-fault-test         0000 OFF "${R}" -DAMINDS_SMP_FAULT_TEST=ON
row vsync-align            0000 OFF "${R}" -DAMINDS_VSYNC_ALIGN=ON
row vsync-probe            0000 OFF "${R}" -DAMINDS_VSYNC_PROBE=ON
row no-music               0000 OFF "${R}" -DAMINDS_NO_MUSIC=ON
row bringup                0000 OFF "${R}" -DAMINDS_BRINGUP_STAGES=ON
echo "--- the typed USB images that keep their meaning (DS-3.5; the hash image with the host, DS-5.1, is T-HU-REFUSALS')"
row usb-host-typed         1111 ON  "${R}" -DAMINDS_USB_HOST=ON
row usb-kbd-alone          1100 OFF "${R}" -DAMINDS_USB_PTR=OFF -DAMINDS_EXT_DRIVES=OFF
echo "  [INFO] ${NROW} configuration rows, ${NBAD} failed"

# ---------------------------------------------------------------- STALE (N-6; DS-8.1 (e))
if want_row STALE; then
    cfg stale1 "${R}" -DAMINDS_USB_HOST=OFF; s1="$(state)"
    cfg stale1 "${R}"; s2="$(state)"
    cfg stale2; s3="$(state)"
    cfg stale2 "${R}"; s4="$(state)"
    case "${s1}|${s2}|${s3}|${s4}" in
        "rc=0 usb=0000 xd=ON tok=00001|rc=0 usb=0000 xd=ON tok=00001|rc=0 usb=0000 xd=OFF tok=00000|rc=0 usb=0000 "*)
            rule STALE ok "a directory first configured with -DAMINDS_USB_HOST=OFF and reconfigured with no option keeps the host absent (${s2}); one first configured without the ROM and reconfigured with it keeps it absent (${s4}): the value first computed stays (use a fresh, named directory)";;
        *) rule STALE bad "first -DAMINDS_USB_HOST=OFF then nothing: ${s1} -> ${s2}; first no ROM then the ROM: ${s3} -> ${s4}";;
    esac
fi
[ "${FAIL}" = 0 ] && echo "check_default_switch: PASS (every row holds)" || echo "check_default_switch: FAIL"
exit "${FAIL}"
