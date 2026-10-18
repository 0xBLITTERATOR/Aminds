#!/usr/bin/env bash
#
# build_lot_images.sh - R0546 Gate 4 finding B1-HANG, THE LAYOUT LOTTERY (Francesco, 2026-10-18, verbatim: "ok test con più disposizioni";
# docs/gate4_lottery.md): 32 kernels, State of the Art only, from a COMMITTED CLEAN TREE (`git clone` at the commit, outside every work tree, never
# written to) in FRESH, NAMED build directories (ADR-0082 D2's cache trap). DIAGNOSTIC (arm U) and CANDIDATE (arm X) kernels, never product images.
#     U00       r0546-bench-f  F's recipe + -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_LOT=U00: placement row 00 = (0,0,0,0), so the F kernel BYTE FOR BYTE
#                              (kernel8.img and ELF equal to bench_images_r0546.txt's F State of the Art row, 3ad0408d..., built from 14cceab0)  build-r0546-lot-u00
#     U01-U15   r0546-lot-uNN  F's recipe + -DAMINDS_FLIP_LOT=UNN: F's code linked at placement row NN                                     build-r0546-lot-uNN
#     X00-X15   r0546-lot-xNN  F's recipe + -DAMINDS_FLIP_LOT=XNN: F with D9's change (AM_CORES_FLIP_DIAG_NOHOOK: the publication's clean without the
#                              wait hook, every other caller unchanged; A-1's numbers kept), linked at placement row NN                           build-r0546-lot-xNN
#   The placement row (A, B, C, E) is the table in src/hal/rpi4/CMakeLists.txt (_aminds_lot_rows), repeated here as ROWS and checked against the
#   configure witness: A = a pad before .text's inputs (all code), B = after LTO partition 0's .text (the machine against the HAL glue), C = inside
#   .data, E = before .bss (whole pages).
#   Checks, each a PASS/FAIL line: the machine diff against R0546's base is EMPTY and the src/hal files changed are in declared_hal_files_r0546.txt;
#   per kernel the configure witnesses ("R0546 flip: ON, cut: ON, cal: OFF", "R0542 cores: ON", "R0546 flip lottery: <V> (pads A=.. B=.. C=.. E=..")
#   and no "R0546 flip diag:" line; -Wall -Wextra -Werror in the flags; the banner: the name, F's configuration string exactly (no lottery or diag
#   token), the tokens present and absent; the numbers core 2 is handed are A-1's (as F: 0x2ee0 not materialised, phi -4,907's 0x132b/0xecd5
#   present); tools/check_rpi4_boot_image.sh; tests/check_flip_worker.sh (F1-F10) and --selftest; tests/check_den_worker.sh kind C (W9) and
#   --selftest; tests/check_cores_board_structure.sh and --selftest; THE CLEAN read back from the linked image (U: the publication's clean calls
#   the hook through a register, as F; X: no register branch and the stride reloaded from g_clean_stride, as D9; both: am_fb_rpi4_init keeps its
#   hook, no diagnostic unit, core 3 idle); THE PLACEMENT against the arm's row 00 (U00 for U, X00 for X), symbol by symbol from nm: every code
#   symbol below the vectors moved by A (LTO partition 0) or by A+B rounded up by at most 48 bytes (the rest, monotonic), hal_wait_cb by A exactly
#   and am_bus_present by A+B exactly, every code symbol from the vectors (0x116000) on and every .rodata symbol unmoved, every .data symbol by C,
#   every .bss symbol (and _stack_top) by E, the sections' addresses accordingly; U00 equal to F (sha256, kernel8.img and ELF); the sixteen measured
#   placements of each arm pairwise different, and the 32 nm listings pairwise different; X_k's data layout compared with U_k's (reported).
#   Sizes and sha256 go to <out-dir>/build-r0546-tables/lot_images_r0546.txt (copy committed as tests/target/lot_images_r0546.txt for the run sheet),
#   and the measured placements to <out-dir>/build-r0546-tables/lot_placement_r0546.txt.
# The Kickstart ROM is read in place by CMake (never copied); the diskette is a NAME in the image (no ADF is read here).
# Usage:  bash build_lot_images.sh <commit> [out-dir]      (out-dir defaults to the repository root, where build-*/ is ignored); exit non-zero on a FAIL
#         BENCH_TMP: the scratch parent (must be outside every work tree). LOT_ONLY="U00 X03 ..." builds a subset (the cross-variant checks then skip).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_lot_images.sh <commit> [out-dir]}"
OUT="$(cd "${2:-${REPO}}" && pwd)"
BASE=62c53946
F_IMG=3ad0408d9f6ad5f8139b0d0f84bc13aa137133b14afc28904fe6c04b14b650eb
F_ELF=7aba267fbe4f8491f893e68e9f7c5c3735760af1401af9ddb95156fc0bd08266
ROWS=(0:0:0:0 464:192:20:4096 96:384:40:8192 560:128:60:12288 128:336:16:4096 592:80:36:8192 224:272:56:12288 688:16:12:0 256:224:32:8192
      720:416:52:12288 352:160:8:0 816:352:28:4096 384:112:48:12288 16:304:4:0 480:48:24:4096 112:240:44:8192)
FCFG="layout=default kickstart=yes music=on stages=off smp=on smp-cores=on flip-core=on flip-cut=on disk=State of the Art (Spaceballs).adf"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${BENCH_TMP:-${TMPDIR:-/tmp}}/r0546_lot.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
export TMPDIR="${X}"   # the LTO link's ltrans files
T="${X}/t"
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${T}" && git -C "${T}" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${T}" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone at ${CC} is not clean"; exit 2; }
echo "=== R0546 build_lot_images.sh: the layout lottery, arms U (F) and X (F + D9's change), 16 placements each (finding B1-HANG) from ${CC:0:12} (a clean clone outside every work tree); build directories in ${OUT} ==="
if [ -z "$(git -C "${T}" diff "${BASE}" "${CC}" -- src/machine include reference third_party tools)" ]; then echo "  [PASS] the machine diff: git diff ${BASE} ${CC:0:12} -- src/machine include reference third_party tools is empty"
else echo "  [FAIL] the machine diff is not empty"; FAIL=1; fi
DECL="${T}/releases/R0546_Flip_Core/tests/target/declared_hal_files_r0546.txt"
OUTSIDE="$(git -C "${T}" diff --name-only "${BASE}" "${CC}" -- src/hal | grep -vxF -f <(grep -v '^#' "${DECL}" | sed '/^$/d'))"
if [ -z "${OUTSIDE}" ]; then echo "  [PASS] the src/hal files changed since ${BASE} are all in the declared list"; else echo "  [FAIL] src/hal files changed outside the declared list: ${OUTSIDE}"; FAIL=1; fi
# the table in CMakeLists.txt is the one this script checks against
TROWS="$(grep -o 'set(_aminds_lot_rows "[^"]*")' "${T}/src/hal/rpi4/CMakeLists.txt" | sed 's/.*"\(.*\)".*/\1/' | tr ';' ' ')"
if [ "${TROWS}" = "${ROWS[*]}" ]; then echo "  [PASS] the placement table in src/hal/rpi4/CMakeLists.txt is this script's ROWS (16 rows)"; else echo "  [FAIL] the placement table differs: CMake '${TROWS}' vs ROWS '${ROWS[*]}'"; FAIL=1; fi
NM="${TCBIN}/aarch64-none-elf-nm"; OD="${TCBIN}/aarch64-none-elf-objdump"; RE="${TCBIN}/aarch64-none-elf-readelf"
TABROWS=""; PLACE=""
ALL=""; for a in U X; do for i in $(seq -w 0 15); do ALL="${ALL} ${a}${i}"; done; done
ONLY=" ${LOT_ONLY:-${ALL}} "
for V in ${ALL}; do
    [ "${ONLY#* ${V} }" != "${ONLY}" ] || continue
    arm="${V:0:1}"; nn="${V:1:2}"; k=$((10#${nn})); v="${V,,}"
    IFS=: read -r PA PB PC PE <<< "${ROWS[${k}]}"
    if [ "${V}" = U00 ]; then n=r0546-bench-f; else n="r0546-lot-${v}"; fi
    dd="build-r0546-lot-${v}"; D="${OUT}/${dd}"; img="${D}/kernel8.img"; elf="${D}/aminds_rpi4_boot.elf"
    rm -rf "${D}"
    if ! cmake -B "${D}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" \
         "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${SOTA}" -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=ON \
         -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF "-DAMINDS_FLIP_LOT=${V}" > "${D}.cfg.log" 2>&1; then
        echo "  [FAIL] ${v}: configure: $(grep -m1 -A1 'CMake Error' "${D}.cfg.log" | tail -1)"; FAIL=1; continue; fi
    if ! cmake --build "${D}" -j4 > "${D}.build.log" 2>&1; then echo "  [FAIL] ${v}: build (under -Wall -Wextra -Werror): $(grep -m1 error "${D}.build.log")"; FAIL=1; continue; fi
    ok=1; why=""
    for w in "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0546 flip lottery: ${V} (pads A=${PA} B=${PB} C=${PC} E=${PE};"; do grep -qF -- "${w}" "${D}.cfg.log" || { ok=0; why="${why} [configure lacks '${w}']"; }; done
    grep -q 'R0546 flip diag:' "${D}.cfg.log" && { ok=0; why="${why} [a flip diag line]"; }
    grep -qE -- '-W(all|extra)' "${D}/CMakeFiles/aminds_rpi4_boot.dir/flags.make" && grep -q -- '-Werror' "${D}/CMakeFiles/aminds_rpi4_boot.dir/flags.make" || { ok=0; why="${why} [flags lack -Wall -Wextra -Werror]"; }
    pres="smp=on smp-cores=on flip-core=on flip-cut=on"; abs="flip-diag= flip-lot flip-cal=on cores-k=on cores-fw=on board-hash=on cores-depth="
    for t in ${pres}; do grep -qa -- " ${t}" "${img}" || { ok=0; why="${why} [banner lacks ${t}]"; }; done
    for t in ${abs}; do grep -qa -- " ${t}" "${img}" && { ok=0; why="${why} [banner holds ${t}]"; }; done
    grep -qaF -- "${FCFG}" "${img}" || { ok=0; why="${why} [the configuration string is not F's]"; }
    grep -qaF -- "${n}" "${img}" || { ok=0; why="${why} [the image lacks its name]"; }
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${v} ${dd}: configure 'R0546 flip: ON, cut: ON, cal: OFF', 'R0542 cores: ON', 'R0546 flip lottery: ${V} (pads A=${PA} B=${PB} C=${PC} E=${PE}', no diag line; banner: name ${n}, F's configuration string exactly; none of ${abs// /, }; built under -Wall -Wextra -Werror" \
                      || { echo "  [FAIL] ${v} ${dd}:${why}"; FAIL=1; }
    "${OD}" -d --no-show-raw-insn "${elf}" > "${D}.dis.log" 2>/dev/null
    # the numbers core 2 is handed: A-1's, as F's (build_diag_images.sh's differential witness, the F side)
    python3 -I -B - "${D}.dis.log" > "${X}/nums" 2>&1 <<'PY'
import re, sys
txt = open(sys.argv[1], encoding="utf-8", errors="replace").read()
def n(h): return len(re.findall(r"\bmov[kn]?\s+[wx]\d+, #0x%s\b" % h, txt))
a, b, c = n("2ee0"), n("132b"), n("ecd5")
ok = a == 0 and b + c > 0
print("A-1's numbers as F: 0x2ee0 (12,000) materialised %d time(s), 0x132b %d and 0xecd5 %d time(s) (phi -4,907) - %s" % (a, b, c, "as F" if ok else "NOT as F"))
sys.exit(0 if ok else 1)
PY
    if [ $? -eq 0 ]; then echo "  [PASS] ${v}: $(cat "${X}/nums")"; else echo "  [FAIL] ${v}: $(cat "${X}/nums")"; FAIL=1; fi
    # the scans of every cores flip image (build_flip_images.sh's, unchanged)
    if RPI4_NM="${NM}" RPI4_OBJDUMP="${OD}" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${D}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${D}.bi.log"; then
        echo "  [PASS] ${v}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${D}.bi.log") PASS; $(grep -o '\.bss is [0-9]* bytes (g_machine [0-9]*; bound \[[0-9]*, [0-9]*)' "${D}.bi.log" | head -1))"
    else echo "  [FAIL] ${v}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${D}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_flip_worker.sh" "${elf}" > "${D}.fscan.log" 2>&1; then echo "  [PASS] ${v}: check_flip_worker.sh F1-F10 ($(grep -o 'static chain from smp_flip_worker_main is [0-9]* bytes' "${D}.fscan.log"))"
    else echo "  [FAIL] ${v}: check_flip_worker.sh: $(grep '\[FAIL\]' "${D}.fscan.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_flip_worker.sh" --selftest "${elf}" > "${D}.fscanst.log" 2>&1; then echo "  [PASS] ${v}: check_flip_worker.sh --selftest ($(grep -c 'selftest: mutant' "${D}.fscanst.log") mutants, each failing its rule alone; the identity case passes)"
    else echo "  [FAIL] ${v}: check_flip_worker.sh --selftest: $(grep '\[FAIL\]' "${D}.fscanst.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_den_worker.sh" "${elf}" C > "${D}.w9.log" 2>&1; then echo "  [PASS] ${v}: check_den_worker.sh (kind C), unchanged ($(grep -c '\[PASS\] W9-' "${D}.w9.log") rules)"
    else echo "  [FAIL] ${v}: check_den_worker.sh: $(grep '\[FAIL\]' "${D}.w9.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_den_worker.sh" --selftest "${elf}" C > "${D}.w9st.log" 2>&1; then echo "  [PASS] ${v}: check_den_worker.sh --selftest ($(grep -c 'fails W9-' "${D}.w9st.log") mutants killed, each by its rule alone)"
    else echo "  [FAIL] ${v}: check_den_worker.sh --selftest: $(grep '\[FAIL\]' "${D}.w9st.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_cores_board_structure.sh" "${elf}" > "${D}.cbs.log" 2>&1; then echo "  [PASS] ${v}: check_cores_board_structure.sh ($(grep -c '\[PASS\] S' "${D}.cbs.log") rules)"
    else echo "  [FAIL] ${v}: check_cores_board_structure.sh: $(grep '\[FAIL\]' "${D}.cbs.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_cores_board_structure.sh" --selftest "${elf}" > "${D}.cbsst.log" 2>&1; then echo "  [PASS] ${v}: check_cores_board_structure.sh --selftest ($(grep -c "selftest: mutant .* fails S" "${D}.cbsst.log") mutants killed)"
    else echo "  [FAIL] ${v}: check_cores_board_structure.sh --selftest: $(grep '\[FAIL\]' "${D}.cbsst.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    # THE CLEAN, read back from the linked image (build_diag_images.sh's D9 check, with U's side)
    "${NM}" -n -S "${elf}" > "${D}.nm.log"
    python3 -I -B - "${D}.dis.log" "${D}.nm.log" "${arm}" > "${D}.clean.log" 2>&1 <<'PY'
import re, sys
dis = open(sys.argv[1], encoding="utf-8", errors="replace").read(); nm = open(sys.argv[2]).read(); arm = sys.argv[3]
def body(name):
    m = re.search(r"^[0-9a-f]+ <(%s(?:\.[a-z]+\.\d+)*)>:\n(.*?)(?:\n\n|\Z)" % re.escape(name), dis, re.M | re.S)
    return (m.group(1), m.group(2)) if m else (None, "")
st = re.search(r"^([0-9a-f]+) [0-9a-f]+ d g_clean_stride$", nm, re.M)
stride = int(st.group(1), 16) if st else None
ok, why = True, []
pn, pb = body("am_fb_rpi4_fc_publish_closing")
ndc, nrb = len(re.findall(r"\tdc\tcvac,", pb)), len(re.findall(r"\t(blr|br)\t", pb))
pages = {int(a, 16): r for r, a in re.findall(r"adrp\t(x\d+), ([0-9a-f]+) <", pb)}
loads = re.findall(r"ldr\tw\d+, \[(x\d+), #(\d+)\]", pb)
reload = stride is not None and any((stride & ~0xFFF) in pages and pages[stride & ~0xFFF] == r and int(o) == (stride & 0xFFF) for r, o in loads)
if pn is None or ndc < 1:
    ok = False; why.append("publication %s: dc cvac %d" % (pn, ndc))
elif arm == "X" and (nrb != 0 or not reload):
    ok = False; why.append("X: publication %s has %d register branch(es), stride reload %s (want 0 and True, as D9)" % (pn, nrb, reload))
elif arm == "U" and nrb < 1:
    ok = False; why.append("U: publication %s has no register branch (F calls the wait hook from it)" % pn)
inn, ib = body("am_fb_rpi4_init")
if inn is None or len(re.findall(r"\tdc\tcvac,", ib)) < 1 or len(re.findall(r"\tblr\t", ib)) < 1:
    ok = False; why.append("am_fb_rpi4_init's clean lost its hook (%s)" % inn)
idle = body("smp_idle")[1]
if re.search(r"cmp\tx21, #0x3", idle) or re.search(r" am_fd[wp]_", nm):
    ok = False; why.append("a diagnostic unit or core 3's branch is present")
desc = ("no register branch, the stride reloaded from g_clean_stride (0x%x) in the loop (D9's change)" % stride) if arm == "X" else ("%d register branch(es): the wait hook called from the clean, as F" % nrb)
print(("publication %s: %d dc cvac, %s; am_fb_rpi4_init keeps its hook; no diagnostic unit, core 3 idle" % (pn, ndc, desc)) if ok else "; ".join(why))
sys.exit(0 if ok else 1)
PY
    if [ $? -eq 0 ]; then echo "  [PASS] ${v}: $(cat "${D}.clean.log")"; else echo "  [FAIL] ${v}: $(cat "${D}.clean.log")"; FAIL=1; fi
    "${RE}" -S -W "${elf}" > "${D}.sec.log"
    if [ "${V}" = U00 ]; then
        si="$(sha256sum "${img}" | cut -d' ' -f1)"; se="$(sha256sum "${elf}" | cut -d' ' -f1)"
        if [ "${si}" = "${F_IMG}" ] && [ "${se}" = "${F_ELF}" ]; then echo "  [PASS] u00: VARIANT 0 IS F - kernel8.img sha256 ${si} and ELF sha256 ${se} are bench_images_r0546.txt's F State of the Art row (built from 14cceab0)"
        else echo "  [FAIL] u00: not F - kernel8.img ${si:0:16}... (want ${F_IMG:0:16}...), ELF ${se:0:16}... (want ${F_ELF:0:16}...)"; FAIL=1; fi
    fi
    # THE PLACEMENT against the arm's row 00
    R="${OUT}/build-r0546-lot-${arm,,}00"
    if [ -f "${R}.nm.log" ]; then
        python3 -I -B - "${R}.nm.log" "${D}.nm.log" "${R}.sec.log" "${D}.sec.log" "${PA}" "${PB}" "${PC}" "${PE}" > "${D}.place.log" 2>&1 <<'PY'
import re, sys
def syms(p):
    r = {}
    for l in open(p):
        f = l.split()
        if len(f) == 4: r.setdefault(f[3], []).append((int(f[0], 16), f[2]))
        elif len(f) == 3: r.setdefault(f[2], []).append((int(f[0], 16), f[1]))
    return {k: v[0] for k, v in r.items() if len(v) == 1}
def secs(p):
    r = {}
    for l in open(p):
        m = re.match(r"\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)", l)
        if m: r[m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16))
    return r
R, K = syms(sys.argv[1]), syms(sys.argv[2]); SR, SK = secs(sys.argv[3]), secs(sys.argv[4])
A, B, C, E = (int(x) for x in sys.argv[5:9])
VEC = 0x116000
text0, rod0, dat0, bss0 = SR[".text"][0], SR[".rodata"][0], SR[".data"][0], SR[".bss"][0]
bad, cnt = [], {"A": 0, "A+B": 0, "A+B+": 0, "vec": 0, "ro": 0, "C": 0, "E": 0}
code = sorted((a, n, K[n][0] - a) for n, (a, t) in R.items() if t in "tTwW" and n in K and text0 <= a < VEC)
last = -1
for a, n, dl in code:
    if dl == A: cnt["A"] += 1
    elif dl == A + B: cnt["A+B"] += 1
    elif A + B < dl <= A + B + 48 and dl % 16 == 0: cnt["A+B+"] += 1
    else: bad.append(("code", n, hex(a), dl))
    if dl < last: bad.append(("not monotonic", n, hex(a), dl))
    last = dl
for n, (a, t) in R.items():
    if n not in K: continue
    dl = K[n][0] - a
    if t in "tTwW" and (a >= VEC or a < text0):
        cnt["vec"] += 1
        if dl != 0: bad.append(("vectors+", n, hex(a), dl))
    elif t in "rR":
        cnt["ro"] += 1
        if dl != 0: bad.append(("rodata", n, hex(a), dl))
    elif t in "dD":
        cnt["C"] += 1
        if dl != C: bad.append(("data", n, hex(a), dl))
    elif t in "bB":
        cnt["E"] += 1
        if dl != E and not (n in ("__bss_start",)): bad.append(("bss", n, hex(a), dl))
miss = sorted(set(R) ^ set(K))
for n, want in (("hal_wait_cb", A), ("am_bus_present", A + B), ("smp_vectors_el2", 0), ("g_clean_stride", C), ("g_fb", E), ("_stack_top", E)):
    if n not in R or n not in K or K[n][0] - R[n][0] != want: bad.append(("anchor", n, want, (K[n][0] - R[n][0]) if n in R and n in K else None))
for s, want in ((".text", 0), (".rodata", 0), (".data", 0), (".bss", E)):
    if SK[s][0] - SR[s][0] != want: bad.append(("section", s, want, SK[s][0] - SR[s][0]))
if SK[".data"][1] - SR[".data"][1] != C: bad.append(("section size", ".data", C, SK[".data"][1] - SR[".data"][1]))
meas = (R["hal_wait_cb"][0], K["hal_wait_cb"][0] - R["hal_wait_cb"][0], K["am_bus_present"][0] - K["hal_wait_cb"][0] - (R["am_bus_present"][0] - R["hal_wait_cb"][0]),
        K["g_clean_stride"][0] - R["g_clean_stride"][0], K["g_fb"][0] - R["g_fb"][0]) if not bad else None
print("MEASURED A=%d B=%d C=%d E=%d" % meas[1:] if meas else "MEASURED none")
print("code symbols below the vectors: %d moved by A=%d (LTO partition 0), %d by A+B=%d, %d by A+B rounded up (<=48, 64-aligned sections); %d code symbols in .text.boot and from 0x116000 on unmoved; %d .rodata unmoved; %d .data by C=%d; %d .bss by E=%d; %d names not in both; %d deviation(s)"
      % (cnt["A"], A, cnt["A+B"], A + B, cnt["A+B+"], cnt["vec"], cnt["ro"], cnt["C"], C, cnt["E"], E, len(miss), len(bad)))
print("g_clean_stride 0x%x (offset %d in its 64-byte line); hal_wait_cb 0x%x; am_bus_present 0x%x; g_fb 0x%x; .bss 0x%x; _stack_top 0x%x" % (K["g_clean_stride"][0], K["g_clean_stride"][0] % 64, K["hal_wait_cb"][0], K["am_bus_present"][0], K["g_fb"][0], SK[".bss"][0], K["_stack_top"][0]))
for b in bad[:20]: print("  DEV", b)
for m in miss[:20]: print("  ONLY-ONE-SIDE", m)
sys.exit(0 if not bad and not miss else 1)
PY
        if [ $? -eq 0 ]; then echo "  [PASS] ${v}: THE PLACEMENT against ${arm,,}00 - $(sed -n 1p "${D}.place.log"); $(sed -n 2p "${D}.place.log")"
        else echo "  [FAIL] ${v}: the placement against ${arm,,}00: $(head -4 "${D}.place.log" | tr '\n' ' ' | cut -c1-400)"; FAIL=1; fi
        PLACE="${PLACE}${V} $(sed -n 1p "${D}.place.log" | sed 's/MEASURED //') | $(sed -n 3p "${D}.place.log")
"
    else echo "  [FAIL] ${v}: no reference ${arm,,}00 listing (build it first)"; FAIL=1; fi
    grep -E ' [bBdD] ' "${D}.nm.log" | sha256sum | cut -c1-64 > "${D}.nmdata.log"; sha256sum "${D}.nm.log" | cut -c1-64 > "${D}.nmall.log"
    TABROWS="${TABROWS}${V} ${dd} ${n} \"${SOTA}\" $(stat -c %s "${img}") $(sha256sum "${img}" | cut -d' ' -f1) $(stat -c %s "${elf}") $(sha256sum "${elf}" | cut -d' ' -f1) ${ROWS[${k}]}
"
done
# the cross-variant checks (the whole set only)
if [ -z "${LOT_ONLY:-}" ]; then
    for a in U X; do
        nd="$(printf '%s' "${PLACE}" | grep "^${a}" | cut -d'|' -f1 | awk '{print $2,$3,$4,$5}' | sort -u | wc -l)"
        [ "${nd}" -eq 16 ] && echo "  [PASS] arm ${a}: the sixteen measured placements (A, B, C, E) are pairwise different" || { echo "  [FAIL] arm ${a}: ${nd} distinct measured placements of 16"; FAIL=1; }
    done
    na="$(cat "${OUT}"/build-r0546-lot-[ux][0-9][0-9].nmall.log | sort -u | wc -l)"
    [ "${na}" -eq 32 ] && echo "  [PASS] the 32 nm listings (every symbol, address and size) are pairwise different" || { echo "  [FAIL] ${na} distinct nm listings of 32"; FAIL=1; }
    ne=0; for i in $(seq -w 0 15); do cmp -s "${OUT}/build-r0546-lot-u${i}.nmdata.log" "${OUT}/build-r0546-lot-x${i}.nmdata.log" && ne=$((ne + 1)); done
    echo "  [INFO] X_k's data layout (nm types b, B, d, D) equal to U_k's in ${ne} of 16 placements (D9's change is code only, but it shrinks LTO partition 0, which can reorder that partition's .bss: docs/gate4_lottery.md 5.3)"
fi
{
    echo "# R0546 layout lottery (finding B1-HANG; arm U = DIAGNOSTIC kernels, F's code; arm X = CANDIDATE-fix kernels, F + D9's change; NOT product images) from ${CC}; built $(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "# variant directory image-name disk kernel8.img-bytes kernel8.img-sha256 elf-bytes elf-sha256 placement-A:B:C:E"
    printf '%s' "${TABROWS}"
} > "${X}/tab"
{
    echo "# R0546 layout lottery: the placement measured from nm against the arm's row 00 (U00 = F; X00 = F + D9's change at F's placement), from ${CC}"
    echo "# variant A B C E | anchors"
    printf '%s' "${PLACE}"
} > "${X}/place"
mkdir -p "${OUT}/build-r0546-tables"; cp "${X}/tab" "${OUT}/build-r0546-tables/lot_images_r0546.txt"; cp "${X}/place" "${OUT}/build-r0546-tables/lot_placement_r0546.txt"
rm -f "${OUT}"/build-r0546-lot-*.dis.log
echo "--- the kernels (also in ${OUT}/build-r0546-tables/lot_images_r0546.txt)"; sed 's/^/  /' "${X}/tab"
echo "--- the placements (also in ${OUT}/build-r0546-tables/lot_placement_r0546.txt)"; sed 's/^/  /' "${X}/place"
echo "=== $([ "${FAIL}" -eq 0 ] && echo 'ALL CHECKS PASS' || echo 'FAILURES above') ==="
exit "${FAIL}"
