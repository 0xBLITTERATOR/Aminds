#!/usr/bin/env bash
#
# build_flip_images.sh - R0546 (ADR-0084 D8.3, D9, D12, D15.3, D16, annotation A-1, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b;
# A-Q5 b; A-Q6 b"; specs/flip_core.md 11.1, 12.1, 12.4) - THE IMAGES OF THE SITTINGS, from COMMITTED CLEAN TREES (`git clone` at the commit, outside every work
# tree, never written to) in FRESH, NAMED build directories (the cache trap of ADR-0082 D2: CMake caches an option on its first configure). The Kickstart ROM
# is read in place by CMake (never copied); a diskette is a NAME in the image (the card holds it), so no ADF is read here. Names of equal length (R0539's
# rule): r0546-bench-f, -s, -g, -c, -m and R0544's r0544-bench-h (13 characters).
#
#   GATE 3 PART B (sitting (b)) - every arm unless ARMS restricts it (ARMS="cal F G S X H" is the default; M is Part A's and is built only if named):
#     cal  r0546-bench-c  -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON -DAMINDS_SMP=ON                                build-r0546-cal
#          (the calibration image: compared with the image sat on 2026-10-15, kernel8.img sha256 87f1d3c4...; equal at B1, different from B2 on by the
#          shared driver's cut/mix fields, unreachable in it - a NOTE, not a FAIL: sitting (a) is done and is not repeated)
#     F    r0546-bench-f  ROM, -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=ON (cores ON, the computed default),
#                         -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF (both their defaults, typed as R0543's recipe types them), per title    build-r0546-f-<title>
#     G    r0546-bench-g  F with -DAMINDS_FLIP_CUT=OFF, State of the Art (the optional diagnostic boot, D12.6)                          build-r0546-g-sota
#     S    r0546-bench-s  R0543's S recipe at 6c5b1c34 (a second clean clone; never this commit): ROM, VSYNC OFF, no cores option, per title   build-r0546-s-<title>
#     X    r0546-bench-s  THIS commit with -DAMINDS_SMP_CORES=OFF and the S recipe, State of the Art: cmp-identical to S's (V6: the S arm is this tree with one
#                         flag, as R0543's X proved for its S)                                                                          build-r0546-x-sota
#     H    r0544-bench-h  A-Q5 (b): R0544's build_hash_images.sh, UNCHANGED (its text at 62c53946), run at 62c53946 - the images of the two H boots and the
#                         comparison tools (build-r0544-h-capricorn, build-r0544-h-wb13, build-r0544-cmp); and THIS script's H build at <commit> under the same
#                         name and diskette (build-r0546-h-capricorn, build-r0546-h-wb13), both identities clean (no -dirty), compared with cmp after the
#                         40-hex build id is replaced by a fixed string on both sides (kernel8.img and ELF)
#     M    r0546-bench-m  Part A's measurement image recipe (-DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF) - only if ARMS names it; built after annotation A-1 it
#                         is NOT the image sat (that one is 66d4240f's, sha256 bd164895...)                                              build-r0546-m-sota
#   Checks, each a PASS/FAIL line: the machine diff against the base is EMPTY and the src/hal files changed are in declared_hal_files_r0546.txt (SPEC 12.1,
#   12.4); per image the configure witness "R0546 flip: <core>, cut: <cut>, cal: <cal>" (and "R0542 cores: ON|OFF"), the banner tokens present and absent,
#   the name and disk=; the build under the global -Wall -Wextra -Werror (a warning fails the build); tools/check_rpi4_boot_image.sh; on every image holding
#   the flip worker (F, G, M, cal) tests/check_flip_worker.sh and its --selftest; on every cores image (F, G, M) tests/check_den_worker.sh (kind C) and its
#   --selftest and tests/check_cores_board_structure.sh and its --selftest. The sizes and sha256 of every kernel8.img and ELF go to
#   <out-dir>/build-r0546-tables/bench_images_r0546.txt (R0543's row form, which speedup_reading.py --images quotes; git-ignored there, a copy is committed
#   as tests/target/bench_images_r0546.txt for the run sheet).
#   [Gate 3 part C, 2026-10-31: on F, G and M the numbers read back from the ELF are annotation A-2's (phi -6,112 us; A-1's absent), and on F the
#   publication's clean holds no wait-hook call while am_fb_rpi4_init's keeps one (the level-1 fix of finding B1-HANG, "correzione D9").]
#   [Gate 5, the freeze (ADR-0084 D8.5, SPEC 11.1 last row and 12.4: "the freeze byte-proof is run by build_flip_images.sh at the freeze"): arm D -
#   the DEFAULT Kickstart image of <commit>, typed with nothing but the ROM, the image name r0546-bench-f and the diskette (build-r0546-d-<title>),
#   must be cmp-identical (kernel8.img and ELF) to this commit's F of the same title when F is built in the same run, and its kernel8.img and ELF
#   sha256 must be the SAT F images' (sitting (b2), 2026-10-31, built from 8ca283b1: the three rows below); the configure line must read
#   "R0546 flip: ON, cut: ON, cal: OFF" with "R0542 cores: ON".]
# Usage:  bash build_flip_images.sh <commit> [out-dir]      (out-dir defaults to the repository root, where build-*/ is ignored); exit non-zero on a FAIL
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_flip_images.sh <commit> [out-dir]}"
OUT="$(cd "${2:-${REPO}}" && pwd)"
ARMS=" ${ARMS:-cal F G S X H} "
BASE=62c53946
S_COMMIT=6c5b1c34
SAT_CAL=87f1d3c43de095cb718801bbf0d32cc54969533e26c0515c6a46f49dac9bfb52
# [Gate 5] the sat F images of sitting (b2) (tests/target/bench_images_r0546.txt at 8ca283b1): title kernel8.img-sha256 elf-sha256
SAT_F_sota="adc969dca5dd9404d705374051e3fc9f2c07b420c20a846a7bd51e87bb953d4f fd6f67676c0a0bb5b4a722ca77b261d53680d51d7d3d79b848d5e85464e9677e"
SAT_F_capricorn="10a821b3697ee4cac21e00749844cb451eb7795d6dc79b375aa3570b909a15c8 f4b5a66bc18b129b5d03cf614a69279a501a166d9b56ea6dd88e0b1c58fd1946"
SAT_F_wb13="5564ebd95517f447b117c139e699264527ec6ef5192eaec41c8999cabf21cb85 41b2f8588b75741f2869aab520c1f84e158433cafff9328150838e79f0ae0ca4"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"; CAPR="Capricorn One (Cydonia).adf"; WB13="Wb13_1.adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
BASEC="$(git -C "${REPO}" rev-parse --verify "${BASE}^{commit}")"; SC="$(git -C "${REPO}" rev-parse --verify "${S_COMMIT}^{commit}")"
X="$(mktemp -d "${BENCH_TMP:-${TMPDIR:-/tmp}}/r0546_bench.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
clone() {   # clone <commit> <dir>
    git clone --quiet --no-hardlinks --no-checkout "${REPO}" "$2" && git -C "$2" checkout --quiet --detach "$1" || { echo "[FAIL] cannot clone ${REPO} at $1"; exit 2; }
    [ -z "$(git -C "$2" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone at $1 is not clean"; exit 2; }
}
clone "${CC}" "${X}/t"; T="${X}/t"
echo "=== R0546 build_flip_images.sh: arms${ARMS}from ${CC:0:12} (clean clones outside every work tree; S from ${SC:0:12}; H's base ${BASEC:0:12}); build directories in ${OUT} ==="
# the machine diff and the declared src/hal list
if [ -z "$(git -C "${T}" diff "${BASE}" "${CC}" -- src/machine include reference third_party tools)" ]; then echo "  [PASS] the machine diff: git diff ${BASE} ${CC:0:12} -- src/machine include reference third_party tools is empty"
else echo "  [FAIL] the machine diff is not empty: $(git -C "${T}" diff --stat "${BASE}" "${CC}" -- src/machine include reference third_party tools | tail -1)"; FAIL=1; fi
DECL="${T}/releases/R0546_Flip_Core/tests/target/declared_hal_files_r0546.txt"
OUTSIDE="$(git -C "${T}" diff --name-only "${BASE}" "${CC}" -- src/hal | grep -vxF -f <(grep -v '^#' "${DECL}" | sed '/^$/d'))"
if [ -z "${OUTSIDE}" ]; then echo "  [PASS] the src/hal files changed since ${BASE} ($(git -C "${T}" diff --name-only "${BASE}" "${CC}" -- src/hal | wc -l)) are all in the declared list"
else echo "  [FAIL] src/hal files changed outside the declared list: ${OUTSIDE}"; FAIL=1; fi
build() {   # build <tree> <dir> <name> [options...]
    local tr="$1" dd="${OUT}/$2" n="$3"; shift 3
    rm -rf "${dd}"
    cmake -B "${dd}" -S "${tr}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${tr}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" "$@" > "${dd}.cfg.log" 2>&1 || { echo "  [FAIL] configure $2: $(grep -m1 -A1 'CMake Error' "${dd}.cfg.log" | tail -1)"; FAIL=1; return 1; }
    cmake --build "${dd}" -j4 > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $2 (under -Wall -Wextra -Werror): $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
    return 0
}
ROWS=""
row() {   # row <arm> <dir> <name> <disk>
    ROWS="${ROWS}$1 $2 $3 \"$4\" $(stat -c %s "${OUT}/$2/kernel8.img") $(sha256sum "${OUT}/$2/kernel8.img" | cut -d' ' -f1) $(stat -c %s "${OUT}/$2/aminds_rpi4_boot.elf" 2>/dev/null || echo -) $(sha256sum "${OUT}/$2/aminds_rpi4_boot.elf" 2>/dev/null | cut -d' ' -f1)
"
}
scan() {   # scan <arm> <dir> <tree> <flip 0|1> <cores 0|1>: the boot-image check, the F-rules, the Denise rules and the board structure
    local k="$1" dd="$2" tr="$3" fl="$4" co="$5" img="${OUT}/$2/kernel8.img" elf="${OUT}/$2/aminds_rpi4_boot.elf"
    if RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" bash "${tr}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${OUT}/${dd}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/${dd}.bi.log"; then
        echo "  [PASS] ${k} ${dd}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/${dd}.bi.log") PASS; $(grep -o '\.bss is [0-9]* bytes (g_machine [0-9]*; bound \[[0-9]*, [0-9]*)' "${OUT}/${dd}.bi.log" | head -1))"
    else echo "  [FAIL] ${k} ${dd}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/${dd}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if [ "${fl}" = 1 ]; then
        if bash "${T}/tests/check_flip_worker.sh" "${elf}" > "${OUT}/${dd}.fscan.log" 2>&1; then echo "  [PASS] ${k} ${dd}: check_flip_worker.sh F1-F10 ($(grep -o 'static chain from smp_flip_worker_main is [0-9]* bytes' "${OUT}/${dd}.fscan.log"); census: $(grep -o 'census (image kind [a-z]*): .*' "${OUT}/${dd}.fscan.log" | cut -c1-90))"
        else echo "  [FAIL] ${k} ${dd}: check_flip_worker.sh: $(grep '\[FAIL\]' "${OUT}/${dd}.fscan.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
        if bash "${T}/tests/check_flip_worker.sh" --selftest "${elf}" > "${OUT}/${dd}.fscanst.log" 2>&1; then echo "  [PASS] ${k} ${dd}: check_flip_worker.sh --selftest ($(grep -c 'selftest: mutant' "${OUT}/${dd}.fscanst.log") mutants, each failing its rule alone; the identity case passes)"
        else echo "  [FAIL] ${k} ${dd}: check_flip_worker.sh --selftest: $(grep '\[FAIL\]' "${OUT}/${dd}.fscanst.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    fi
    if [ "${co}" = 1 ]; then
        if bash "${T}/tests/check_den_worker.sh" "${elf}" C > "${OUT}/${dd}.w9.log" 2>&1; then echo "  [PASS] ${k} ${dd}: check_den_worker.sh (kind C), unchanged ($(grep -c '\[PASS\] W9-' "${OUT}/${dd}.w9.log") rules)"
        else echo "  [FAIL] ${k} ${dd}: check_den_worker.sh: $(grep '\[FAIL\]' "${OUT}/${dd}.w9.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
        if bash "${T}/tests/check_den_worker.sh" --selftest "${elf}" C > "${OUT}/${dd}.w9st.log" 2>&1; then echo "  [PASS] ${k} ${dd}: check_den_worker.sh --selftest ($(grep -c 'fails W9-' "${OUT}/${dd}.w9st.log") mutants killed, each by its rule alone)"
        else echo "  [FAIL] ${k} ${dd}: check_den_worker.sh --selftest: $(grep '\[FAIL\]' "${OUT}/${dd}.w9st.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
        if bash "${T}/tests/check_cores_board_structure.sh" "${elf}" > "${OUT}/${dd}.cbs.log" 2>&1; then echo "  [PASS] ${k} ${dd}: check_cores_board_structure.sh ($(grep -c '\[PASS\] S' "${OUT}/${dd}.cbs.log") rules)"
        else echo "  [FAIL] ${k} ${dd}: check_cores_board_structure.sh: $(grep '\[FAIL\]' "${OUT}/${dd}.cbs.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
        if bash "${T}/tests/check_cores_board_structure.sh" --selftest "${elf}" > "${OUT}/${dd}.cbsst.log" 2>&1; then echo "  [PASS] ${k} ${dd}: check_cores_board_structure.sh --selftest ($(grep -c "selftest: mutant .* fails S" "${OUT}/${dd}.cbsst.log") mutants killed)"
        else echo "  [FAIL] ${k} ${dd}: check_cores_board_structure.sh --selftest: $(grep '\[FAIL\]' "${OUT}/${dd}.cbsst.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    fi
}
tokens() {   # tokens <arm> <dir> <name> <disk> <witness-grep> <present> <absent>
    local k="$1" dd="$2" n="$3" disk="$4" wit="$5" pres="$6" abs="$7" img="${OUT}/$2/kernel8.img" ok=1 why="" t
    for w in ${wit//|/ }; do grep -q -- "${w//_/ }" "${OUT}/${dd}.cfg.log" || { ok=0; why="${why} [configure witness lacks '${w//_/ }']"; }; done
    for t in ${pres}; do grep -qa -- " ${t}" "${img}" || { ok=0; why="${why} [banner lacks ${t}]"; }; done
    for t in ${abs}; do grep -qa -- " ${t}" "${img}" && { ok=0; why="${why} [banner holds ${t}]"; }; done
    [ "${disk}" = "(none)" ] || grep -qaF "disk=${disk}" "${img}" || { ok=0; why="${why} [banner lacks disk=${disk}]"; }
    grep -qaF -- "${n}" "${img}" || { ok=0; why="${why} [the image lacks its name]"; }
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${dd}: configure '${wit//[_|]/ }'; banner holds ${pres// /, }; none of ${abs// /, }; disk=${disk}; name ${n}; built under -Wall -Wextra -Werror" \
                      || { echo "  [FAIL] ${k} ${dd}:${why}"; FAIL=1; }
}
readback() {   # readback <arm> <dir> <cut 0|1> - [Gate 3 part C, 2026-10-31] read back from the linked ELF: the numbers core 2 is handed are
    # annotation A-2's (phi -6,112 us materialised as 0x17e0 or 0xe820; A-1's 0x132b / 0xecd5 and H_guard 12,000's 0x2ee0 absent); with the cut,
    # THE PUBLICATION'S CLEAN: am_fb_rpi4_fc_publish_closing holds the dc cvac loop and no register branch (no wait-hook call, the level-1 fix of
    # finding B1-HANG, "correzione D9"), while am_fb_rpi4_init's clean keeps its hook (a register branch), as the lottery's X check read it
    # [AMENDED BY NAME, R0582 (ADR-0084 Amendment A-4.D1, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; L1; releases/R0582_Clean_Core2/
    #  specs/clean_core2.md CC-15.12 row 4): the publication holds NO dc cvac and no register branch (core 2 cleans: fw_clean); if the LTO link inlined it
    #  (no symbol), none of its three callers (ks_boundary, fc_cut_publish, gov_present_gated) holds a dc cvac; am_fb_rpi4_init keeps its hook]
    local k="$1" dd="$2" cut="$3" elf="${OUT}/$2/aminds_rpi4_boot.elf"
    "${TCBIN}/aarch64-none-elf-objdump" -d --no-show-raw-insn "${elf}" > "${OUT}/${dd}.dis.log" 2>/dev/null
    if python3 -I -B - "${OUT}/${dd}.dis.log" "${cut}" > "${OUT}/${dd}.rb.log" 2>&1 <<'PY'
import re, sys
dis = open(sys.argv[1], encoding="utf-8", errors="replace").read(); cut = sys.argv[2] == "1"
def n(h): return len(re.findall(r"\bmov[kn]?\s+[wx]\d+, #0x%s\b" % h, dis))
def body(name):
    m = re.search(r"^[0-9a-f]+ <(%s(?:\.[a-z]+\.\d+)*)>:\n(.*?)(?:\n\n|\Z)" % re.escape(name), dis, re.M | re.S)
    return (m.group(1), m.group(2)) if m else (None, "")
ok, out = True, []
a2, a1, hg = n("17e0") + n("e820"), n("132b") + n("ecd5"), n("2ee0")
if a2 == 0 or a1 or hg: ok = False
out.append("A-2's phi -6,112 materialised %d time(s) (0x17e0/0xe820), A-1's -4,907 %d (0x132b/0xecd5), 0x2ee0 (12,000) %d" % (a2, a1, hg))
if cut:
    pn, pb = body("am_fb_rpi4_fc_publish_closing"); inn, ib = body("am_fb_rpi4_init")
    ndc, nrb = len(re.findall(r"\tdc\tcvac,", pb)), len(re.findall(r"\t(blr|br)\t", pb))
    ihk = len(re.findall(r"\tblr\t", ib))
    callers = {c: len(re.findall(r"\tdc\tcvac,", body(c)[1])) for c in ("ks_boundary", "fc_cut_publish", "gov_present_gated")}
    if ndc != 0 or nrb != 0 or any(callers.values()) or inn is None or ihk < 1: ok = False   # R0582 (A-4.D1): no clean in the publication
    out.append("the publication %s: %d dc cvac (want 0: R0582, core 2 cleans), %d register branch(es) (want 0); its callers' dc cvac %s; am_fb_rpi4_init: %d register branch(es) (its hook kept)"
               % (pn or "inlined (no symbol)", ndc, nrb, callers, ihk))
print("; ".join(out)); sys.exit(0 if ok else 1)
PY
    then echo "  [PASS] ${k} ${dd}: read back - $(cat "${OUT}/${dd}.rb.log")"
    else echo "  [FAIL] ${k} ${dd}: read back - $(cat "${OUT}/${dd}.rb.log")"; FAIL=1; fi
}
NOTF="flip-core=on flip-cut=on flip-cal=on"
# ---- cal
if [ "${ARMS#* cal }" != "${ARMS}" ] && build "${T}" build-r0546-cal r0546-bench-c -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON -DAMINDS_SMP=ON; then
    tokens cal build-r0546-cal r0546-bench-c "Wb13_1.adf" "R0546_flip:_ON,_cut:_OFF,_cal:_ON" "smp=on flip-core=on flip-cal=on" "flip-cut=on smp-cores=on cores-k=on cores-fw=on board-hash=on"
    scan cal build-r0546-cal "${T}" 1 0
    s="$(sha256sum "${OUT}/build-r0546-cal/kernel8.img" | cut -d' ' -f1)"
    if [ "${s}" = "${SAT_CAL}" ]; then echo "  [PASS] cal: kernel8.img is byte for byte the image sat on 2026-10-15 (sha256 ${SAT_CAL:0:16}...)"
    else echo "  [NOTE] cal: kernel8.img sha256 ${s:0:16}... is not the image sat (${SAT_CAL:0:16}..., 66d4240f): annotation A-1 left the calibration's values as sat (B1 built it byte for byte), and from B2 the shared driver's cut and mix fields are compiled into it too - unreachable there (no on_frame, fc_on never set). Not a sitting image any more; the image sat is rebuilt from 66d4240f"; fi
    row cal build-r0546-cal r0546-bench-c "(none)"
fi
# ---- F and G
if [ "${ARMS#* F }" != "${ARMS}" ]; then
    for spec in "sota|${SOTA}" "capricorn|${CAPR}" "wb13|${WB13}"; do
        IFS='|' read -r tk disk <<< "${spec}"
        if build "${T}" "build-r0546-f-${tk}" r0546-bench-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}" -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=ON -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF; then
            tokens F "build-r0546-f-${tk}" r0546-bench-f "${disk}" "R0546_flip:_ON,_cut:_ON,_cal:_OFF|R0542_cores:_ON" "smp=on smp-cores=on flip-core=on flip-cut=on" "flip-cal=on cores-k=on cores-fw=on board-hash=on cores-depth="
            scan F "build-r0546-f-${tk}" "${T}" 1 1
            readback F "build-r0546-f-${tk}" 1
            row F "build-r0546-f-${tk}" r0546-bench-f "${disk}"
        fi
    done
fi
if [ "${ARMS#* G }" != "${ARMS}" ] && build "${T}" build-r0546-g-sota r0546-bench-g "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${SOTA}" -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF; then
    tokens G build-r0546-g-sota r0546-bench-g "${SOTA}" "R0546_flip:_ON,_cut:_OFF,_cal:_OFF|R0542_cores:_ON" "smp=on smp-cores=on flip-core=on" "flip-cut=on flip-cal=on cores-k=on cores-fw=on board-hash=on cores-depth="
    scan G build-r0546-g-sota "${T}" 1 1
    readback G build-r0546-g-sota 0
    row G build-r0546-g-sota r0546-bench-g "${SOTA}"
fi
if [ "${ARMS#* M }" != "${ARMS}" ] && build "${T}" build-r0546-m-sota r0546-bench-m "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${SOTA}" -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF; then
    tokens M build-r0546-m-sota r0546-bench-m "${SOTA}" "R0546_flip:_ON,_cut:_OFF,_cal:_OFF" "smp=on smp-cores=on flip-core=on" "flip-cut=on flip-cal=on cores-k=on cores-fw=on board-hash=on"
    scan M build-r0546-m-sota "${T}" 1 1
    readback M build-r0546-m-sota 0
    echo "  [NOTE] M: built after annotation A-1, this is NOT the image sat at (a) (66d4240f's r0546-bench-m, sha256 bd164895...): its phi and H_guard are A-1's"
    row M build-r0546-m-sota r0546-bench-m "${SOTA}"
fi
# ---- D (Gate 5, the freeze: the default Kickstart image = the sat F image, ADR-0084 D8.5)
if [ "${ARMS#* D }" != "${ARMS}" ]; then
    for spec in "sota|${SOTA}" "capricorn|${CAPR}" "wb13|${WB13}"; do
        IFS='|' read -r tk disk <<< "${spec}"
        if build "${T}" "build-r0546-d-${tk}" r0546-bench-f "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}"; then
            tokens D "build-r0546-d-${tk}" r0546-bench-f "${disk}" "R0546_flip:_ON,_cut:_ON,_cal:_OFF|R0542_cores:_ON" "smp=on smp-cores=on flip-core=on flip-cut=on" "flip-cal=on cores-k=on cores-fw=on board-hash=on cores-depth="
            dd="${OUT}/build-r0546-d-${tk}"; v="SAT_F_${tk}"; read -r wk we <<< "${!v}"; ok=1; why=""
            gk="$(sha256sum "${dd}/kernel8.img" | cut -d' ' -f1)"; ge="$(sha256sum "${dd}/aminds_rpi4_boot.elf" | cut -d' ' -f1)"
            [ "${gk}" = "${wk}" ] || { ok=0; why="${why} [kernel8.img ${gk:0:16}... is not the sat F's ${wk:0:16}...]"; }
            [ "${ge}" = "${we}" ] || { ok=0; why="${why} [ELF ${ge:0:16}... is not the sat F's ${we:0:16}...]"; }
            ff="${OUT}/build-r0546-f-${tk}"; fnote="F not built in this run"
            if [ "${ARMS#* F }" != "${ARMS}" ] && [ -f "${ff}/kernel8.img" ]; then
                fnote="cmp-identical to this commit's F (build-r0546-f-${tk})"
                for f in kernel8.img aminds_rpi4_boot.elf; do cmp -s "${dd}/${f}" "${ff}/${f}" || { ok=0; why="${why} [${f} differs from this commit's F]"; fnote="differs from this commit's F"; }; done
            fi
            [ "${ok}" -eq 1 ] && echo "  [PASS] D ${tk}: the default Kickstart image (ROM, name and diskette only) is the SAT F image byte for byte - kernel8.img ${gk:0:16}..., ELF ${ge:0:16}... (sitting (b2)); ${fnote}" \
                              || { echo "  [FAIL] D ${tk}:${why}"; FAIL=1; }
            row D "build-r0546-d-${tk}" r0546-bench-f "${disk}"
        fi
    done
fi
# ---- S (R0543's recipe at 6c5b1c34) and X (this commit with one flag)
if [ "${ARMS#* S }" != "${ARMS}" ]; then
    clone "${SC}" "${X}/s"
    for spec in "sota|${SOTA}" "capricorn|${CAPR}" "wb13|${WB13}"; do
        IFS='|' read -r tk disk <<< "${spec}"
        if build "${X}/s" "build-r0546-s-${tk}" r0546-bench-s "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF; then
            tokens S "build-r0546-s-${tk}" r0546-bench-s "${disk}" "R0542_cores:_OFF" "smp=on" "smp-cores=on ${NOTF} cores-k=on cores-fw=on board-hash=on cores-depth="
            scan S "build-r0546-s-${tk}" "${X}/s" 0 0
            row S "build-r0546-s-${tk}" r0546-bench-s "${disk}"
        fi
    done
fi
if [ "${ARMS#* X }" != "${ARMS}" ] && [ -f "${OUT}/build-r0546-s-sota/kernel8.img" ] \
   && build "${T}" build-r0546-x-sota r0546-bench-s "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${SOTA}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_SMP_CORES=OFF; then
    okx=1; for f in kernel8.img aminds_rpi4_boot.elf; do cmp -s "${OUT}/build-r0546-x-sota/${f}" "${OUT}/build-r0546-s-sota/${f}" || okx=0; done
    [ "${okx}" -eq 1 ] && echo "  [PASS] X: this commit with -DAMINDS_SMP_CORES=OFF (build-r0546-x-sota) and R0543's S recipe at ${S_COMMIT} (build-r0546-s-sota) give cmp-identical kernel8.img and ELF: the S arm is this tree with one flag" \
                       || { echo "  [FAIL] X: build-r0546-x-sota differs from build-r0546-s-sota"; FAIL=1; }
fi
# ---- H (A-Q5 (b))
idnorm() { LC_ALL=C sed -E 's/[0-9a-f]{40}(-dirty)?/IDIDIDIDIDIDIDIDIDIDIDIDIDIDIDIDIDIDIDID/g' "$1" > "$2"; }
if [ "${ARMS#* H }" != "${ARMS}" ]; then
    clone "${BASEC}" "${X}/b"
    echo "  --- H: R0544's build_hash_images.sh, unchanged (the base tree's text), at ${BASEC:0:12}: the images of the two H boots and the comparison tools"
    if R0544_REPO="${REPO}" bash "${X}/b/releases/R0544_Cores_Acceptance/tests/target/build_hash_images.sh" "${BASEC}" "${OUT}" > "${OUT}/build-r0544-hash.log" 2>&1; then
        echo "  [PASS] H: R0544's recipe at ${BASEC:0:12}: $(grep -c '\[PASS\]' "${OUT}/build-r0544-hash.log") PASS lines, HASH IMAGES OK (log build-r0544-hash.log)"
    else echo "  [FAIL] H: R0544's recipe: $(grep '\[FAIL\]' "${OUT}/build-r0544-hash.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    for spec in "capricorn|${CAPR}" "wb13|${WB13}"; do
        IFS='|' read -r tk disk <<< "${spec}"
        if build "${T}" "build-r0546-h-${tk}" r0544-bench-h "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${disk}" -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON; then
            a="${OUT}/build-r0546-h-${tk}"; b="${OUT}/build-r0544-h-${tk}"; ok=1; why=""
            grep -qa " board-hash=on id=${CC}" "${a}/kernel8.img" && ! grep -qa " board-hash=on id=${CC}-dirty" "${a}/kernel8.img" || { ok=0; why="${why} [this commit's H identity is not ${CC:0:12} clean]"; }
            grep -qa " board-hash=on id=${BASEC}" "${b}/kernel8.img" && ! grep -qa " board-hash=on id=${BASEC}-dirty" "${b}/kernel8.img" || { ok=0; why="${why} [the base's H identity is not ${BASEC:0:12} clean]"; }
            grep -q 'R0546 flip: OFF, cut: OFF, cal: OFF' "${a}.cfg.log" || { ok=0; why="${why} [the flip core is not OFF in this commit's H]"; }
            for f in kernel8.img aminds_rpi4_boot.elf; do idnorm "${a}/${f}" "${X}/ha"; idnorm "${b}/${f}" "${X}/hb"; cmp -s "${X}/ha" "${X}/hb" || { ok=0; why="${why} [${f} differs after the id is normalised]"; }; done
            [ "${ok}" -eq 1 ] && echo "  [PASS] H ${tk}: H at ${CC:0:12} (flip core off) and R0544's H at ${BASEC:0:12}, the same name r0544-bench-h and diskette, identities clean: kernel8.img and ELF cmp-identical after the 40-hex id is normalised (A-Q5 b)" \
                              || { echo "  [FAIL] H ${tk}:${why}"; FAIL=1; }
            row H "build-r0544-h-${tk}" r0544-bench-h "${disk}"
        fi
    done
fi
{
    echo "# R0546 sitting images - F, G, X, cal (and H's identity build) from ${CC}; S from ${SC} (R0543's recipe); H boots from R0544's recipe at ${BASEC}; built $(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "# arm directory image-name disk kernel8.img-bytes kernel8.img-sha256 elf-bytes elf-sha256"
    printf '%s' "${ROWS}"
} > "${X}/tab"
mkdir -p "${OUT}/build-r0546-tables"; cp "${X}/tab" "${OUT}/build-r0546-tables/bench_images_r0546.txt"
echo "--- the images (also in ${OUT}/build-r0546-tables/bench_images_r0546.txt)"; sed 's/^/  /' "${X}/tab"
echo "=== $([ "${FAIL}" -eq 0 ] && echo 'ALL CHECKS PASS' || echo 'FAILURES above') ==="
exit "${FAIL}"
