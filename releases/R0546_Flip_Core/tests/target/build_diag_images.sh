#!/usr/bin/env bash
#
# build_diag_images.sh - R0546 Gate 4 finding B1-HANG (docs/gate4_finding_b1_hang.md), OPTION A, chosen by Francesco 2026-10-16 ("1", read as
# option A, the first option of section 8): THE THREE DIAGNOSTIC KERNELS of the bisection, State of the Art only, from a COMMITTED CLEAN TREE
# (`git clone` at the commit, outside every work tree, never written to) in FRESH, NAMED build directories (ADR-0082 D2's cache trap). Each is the F
# kernel's recipe (build_flip_images.sh, arm F) with exactly one more thing changed than the one before; names of equal length (R0539's rule, the
# 13 characters of r0546-bench-f):
#     D1  r0546-diag-d1  F + -DAMINDS_FLIP_DIAG=D1: H_guard 12,000 us (M's) in place of A-1's 1,000 us; cut 1, phi -4,907, O2, N 5, n_1 100, L_late    build-r0546-diag-d1
#     D2  r0546-diag-d2  F + -DAMINDS_FLIP_DIAG=D2: D1 and phi 0 (M's) in place of A-1's -4,907 us                                                 build-r0546-diag-d2
#     D3  r0546-diag-d3  D2 with -DAMINDS_FLIP_CUT=OFF: the cut off                                                                                build-r0546-diag-d3
#   [the bisection's second round, 2026-10-17 (D2 stops, D3 runs: the cut implicated; docs/gate4_finding_b1_hang.md Addendum 1, docs/gate4_diag2_kernels.md):]
#     D4  r0546-diag-d4  F + -DAMINDS_FLIP_DIAG=D4: D2 and a per-field trace of core 0's cut path on the console from field 3,700                   build-r0546-diag-d4
#     D5  r0546-diag-d5  F + -DAMINDS_FLIP_DIAG=D5: D2 with ks_cut called directly by fb_on_frame, not through the hook                           build-r0546-diag-d5
#   [the last round, 2026-10-17 (Francesco: "a"; docs/gate4_diag3_kernels.md), both with D2's .data/.bss layout byte for byte:]
#     D6  r0546-diag-d6  F + -DAMINDS_FLIP_DIAG=D6: D2 and D4's print cost as a busy-wait from field 3,700, no new data                           build-r0546-diag-d6
#     D7  r0546-diag-d7  F + -DAMINDS_FLIP_DIAG=D7: D2 and core 0's breadcrumbs outside .data/.bss with core 3's watchdog                         build-r0546-diag-d7
#   [the fourth round, 2026-10-17 (Francesco: "R0546: D9 e D8"; docs/gate4_diag4_kernels.md), with D2's .data/.bss layout byte for byte; D8 is not built (its
#    layout, the record's section 5):]
#     D9  r0546-diag-d9  F + -DAMINDS_FLIP_DIAG=D9: D2 with the wait hook removed from the publication's clean only                                build-r0546-diag-d9
#   [the fifth round, 2026-10-17 (Francesco: "R0546: D10."; docs/gate4_diag5_kernels.md), with D2's .data/.bss layout byte for byte; the kernel D10 is the
#    value DA and D10r the value DR (the banner token keeps D2's two characters: the record's section 5):]
#     DA  r0546-diag-da  F + -DAMINDS_FLIP_DIAG=DA: kernel D10 - D7, the wait hook's pc breadcrumbs, core 3's field trigger, dump and probes          build-r0546-diag-da
#     DR  r0546-diag-dr  F + -DAMINDS_FLIP_DIAG=DR: kernel D10r - D10 with the breadcrumbs around the register reads only                           build-r0546-diag-dr
#   D1-D3 are built again exactly as before, so their rows must reproduce the table committed at eb88800e (the committed copy is checked here);
#   [the last round:] D4 and D5 likewise reproduce the rows committed at ff610562.
#   [the last round's checks, D6 and D7:] THE LAYOUT: every data symbol (nm types b, B, d, D: name, address, size) equal to D2's of the same run, and
#   .text, .rodata, .data and .bss at D2's addresses with D2's .rodata, .data and .bss sizes (the .rodata symbols compared and their differences
#   listed); THE OBJECT: the diagnostic unit (flip_diag_pace.c / flip_diag_watch.c, without LTO) has no .data, .bss or .rodata byte; D6: one call of
#   each of am_fdp_0..3 and no core-3 code; D7: the area above _stack_top (FDW_BASE 0x1000000 + 0x2000), .text.boot under .text's 0x80800, every
#   recorder entry called from core 0's code, and check_core3_watch.py C1-C7 with its --selftest (7 mutants).
#   [the fourth round's checks, D9:] THE LAYOUT against D2 of the same run, as D6 and D7; THE CLEAN: am_fb_rpi4_fc_publish_closing has a dc cvac loop
#   and no register branch (no wait-hook call), and that loop reloads the stride from g_clean_stride (an ldr of nm's address of g_clean_stride, through
#   adrp of its page); the other cleans keep their hook (am_fb_rpi4_init: dc cvac and a register branch, as in D2); no diagnostic unit (no
#   am_fdw_/am_fdp_ symbol) and core 3 idle (no cmp x21, #3 in smp_idle). D1-D7's rows reproduce the committed table (D6 and D7 from acc0cd23).
#   [the fifth round's checks, DA and DR:] THE LAYOUT against D2 of the same run, as D6, D7 and D9; THE OBJECT as D7's (flip_diag_watch.c: no data
#   byte, no undefined symbol); D7's area and entries; check_core3_watch.py --d10 (C1-C9) and its --selftest (11 mutants), its call-site table kept
#   as <dir>.sites.log (it decodes a dump's e= words); THE LINK carries --param=lto-min-partition=10775 (link.txt); THE SITES: the pc crumbs sit in
#   the functions of the register reads (mmio_cs, mmio_conblk_ad, mmio_txfr_len, mmio_quiesce, dma_produce, kbd_input_poll, the polled drain), and
#   in DA also in hal_wait_cb, the publication's clean, mmio_clean and mmio_barrier, none of which DR has. D9's row is now compared with the table too.
#   AMINDS_FLIP_DIAG is the cores default's sixteenth deny term, so every recipe here types -DAMINDS_SMP_CORES=ON (the value F computes).
#   Checks, each a PASS/FAIL line: the machine diff against R0546's base is EMPTY and the src/hal files changed are in declared_hal_files_r0546.txt;
#   per kernel the configure witnesses ("R0546 flip: ON, cut: <cut>, cal: OFF", "R0542 cores: ON", "R0546 flip diag: <D>"), the banner tokens present
#   and absent, the name and disk=, the build under -Wall -Wextra -Werror, tools/check_rpi4_boot_image.sh, tests/check_flip_worker.sh (F1-F10) and
#   its --selftest, tests/check_den_worker.sh kind C (W9) and its --selftest, tests/check_cores_board_structure.sh and its --selftest; and the
#   numbers the kernel hands core 2, read back from the linked ELF against the F kernel's disassembly (H_guard 12,000 materialised; phi -4,907's
#   immediates present in D1, absent in D2-D5) - so a kernel that does not carry its override fails here, not on the board; the trace and the call
#   read back from the linked image (D4: the "[R0546 TR]" text, fb_on_frame loading the hook word and calling through a register; D5: no "[R0546 TR]",
#   fb_on_frame with no register branch and no load of the hook word; D1-D3: no "[R0546 TR]"); and D1-D3's rows against the committed table's
#   (diag_images_r0546.txt, D1-D3 as built from eb88800e). Sizes and sha256 go to <out-dir>/build-r0546-tables/diag_images_r0546.txt (copy committed as
#   tests/target/diag_images_r0546.txt for the run sheet).
# These are DIAGNOSTIC kernels, not product images: outside ADR-0084's numbers by design, nothing is judged on them (docs/gate4_diag_kernels.md).
# The Kickstart ROM is read in place by CMake (never copied); the diskette is a NAME in the image (no ADF is read here).
# Usage:  bash build_diag_images.sh <commit> [out-dir]      (out-dir defaults to the repository root, where build-*/ is ignored); exit non-zero on a FAIL
#         BENCH_TMP: the scratch parent (must be outside every work tree).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_diag_images.sh <commit> [out-dir]}"
OUT="$(cd "${2:-${REPO}}" && pwd)"
BASE=62c53946
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
X="$(mktemp -d "${BENCH_TMP:-${TMPDIR:-/tmp}}/r0546_diag.XXXXXX")"; trap 'rm -rf "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
T="${X}/t"
git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${T}" && git -C "${T}" checkout --quiet --detach "${CC}" || { echo "[FAIL] cannot clone ${REPO} at ${CC}"; exit 2; }
[ -z "$(git -C "${T}" status --porcelain --untracked-files=normal)" ] || { echo "[FAIL] the clone at ${CC} is not clean"; exit 2; }
echo "=== R0546 build_diag_images.sh: the diagnostic kernels D1-D7, D9, DA (D10) and DR (D10r) (finding B1-HANG, option A) from ${CC:0:12} (a clean clone outside every work tree); build directories in ${OUT} ==="
if [ -z "$(git -C "${T}" diff "${BASE}" "${CC}" -- src/machine include reference third_party tools)" ]; then echo "  [PASS] the machine diff: git diff ${BASE} ${CC:0:12} -- src/machine include reference third_party tools is empty"
else echo "  [FAIL] the machine diff is not empty"; FAIL=1; fi
DECL="${T}/releases/R0546_Flip_Core/tests/target/declared_hal_files_r0546.txt"
OUTSIDE="$(git -C "${T}" diff --name-only "${BASE}" "${CC}" -- src/hal | grep -vxF -f <(grep -v '^#' "${DECL}" | sed '/^$/d'))"
if [ -z "${OUTSIDE}" ]; then echo "  [PASS] the src/hal files changed since ${BASE} are all in the declared list"; else echo "  [FAIL] src/hal files changed outside the declared list: ${OUTSIDE}"; FAIL=1; fi
NM="${TCBIN}/aarch64-none-elf-nm"; OD="${TCBIN}/aarch64-none-elf-objdump"
ROWS=""
for spec in "d1|D1|ON|12000|-4907" "d2|D2|ON|12000|0" "d3|D2|OFF|12000|0" "d4|D4|ON|12000|0" "d5|D5|ON|12000|0" "d6|D6|ON|12000|0" "d7|D7|ON|12000|0" "d9|D9|ON|12000|0" "da|DA|ON|12000|0" "dr|DR|ON|12000|0"; do
    IFS='|' read -r k dg cut hg phi <<< "${spec}"
    dd="build-r0546-diag-${k}"; n="r0546-diag-${k}"; D="${OUT}/${dd}"; img="${D}/kernel8.img"; elf="${D}/aminds_rpi4_boot.elf"
    rm -rf "${D}"
    if ! cmake -B "${D}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${n}" \
         "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=${SOTA}" -DAMINDS_SMP_CORES=ON -DAMINDS_FLIP_CORE=ON "-DAMINDS_FLIP_CUT=${cut}" \
         -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF "-DAMINDS_FLIP_DIAG=${dg}" > "${D}.cfg.log" 2>&1; then
        echo "  [FAIL] ${k}: configure: $(grep -m1 -A1 'CMake Error' "${D}.cfg.log" | tail -1)"; FAIL=1; continue; fi
    if ! cmake --build "${D}" -j4 > "${D}.build.log" 2>&1; then echo "  [FAIL] ${k}: build (under -Wall -Wextra -Werror): $(grep -m1 error "${D}.build.log")"; FAIL=1; continue; fi
    ok=1; why=""
    for w in "R0546 flip: ON, cut: ${cut}, cal: OFF" "R0542 cores: ON" "R0546 flip diag: ${dg}"; do grep -qF -- "${w}" "${D}.cfg.log" || { ok=0; why="${why} [configure lacks '${w}']"; }; done
    grep -qE -- '-W(all|extra)' "${D}/CMakeFiles/aminds_rpi4_boot.dir/flags.make" && grep -q -- '-Werror' "${D}/CMakeFiles/aminds_rpi4_boot.dir/flags.make" || { ok=0; why="${why} [flags lack -Wall -Wextra -Werror]"; }
    pres="smp=on smp-cores=on flip-core=on flip-diag=${dg}"; abs="flip-cal=on cores-k=on cores-fw=on board-hash=on cores-depth="
    if [ "${cut}" = ON ]; then pres="${pres} flip-cut=on"; else abs="${abs} flip-cut=on"; fi
    for t in ${pres}; do grep -qa -- " ${t}" "${img}" || { ok=0; why="${why} [banner lacks ${t}]"; }; done
    for t in ${abs}; do grep -qa -- " ${t}" "${img}" && { ok=0; why="${why} [banner holds ${t}]"; }; done
    grep -qaF "disk=${SOTA}" "${img}" || { ok=0; why="${why} [banner lacks disk=]"; }
    grep -qaF -- "${n}" "${img}" || { ok=0; why="${why} [the image lacks its name]"; }
    [ "${ok}" -eq 1 ] && echo "  [PASS] ${k} ${dd}: configure 'R0546 flip: ON, cut: ${cut}, cal: OFF', 'R0542 cores: ON', 'R0546 flip diag: ${dg}'; banner holds ${pres// /, }; none of ${abs// /, }; disk=${SOTA}; name ${n}; built under -Wall -Wextra -Werror" \
                      || { echo "  [FAIL] ${k} ${dd}:${why}"; FAIL=1; }
    # the numbers core 2 is handed (fc_start's stores of ctl.phase_us and ctl.h_guard_us), as a DIFFERENTIAL witness against the F kernel's own
    # disassembly (build-r0546-f-sota at 14cceab0): F materialises no mov/movk/movn of 0x2ee0 (12,000), and holds 0x132b (4,907, put_signed's
    # magnitude) and 0xecd5 (the upper half of -4,907, packed into fc_start's 64-bit store of ctl). So H_guard 12,000 needs a materialised 0x2ee0;
    # phi -4,907 needs 0x132b or 0xecd5; phi 0 needs neither.
    "${OD}" -d --no-show-raw-insn "${elf}" > "${X}/dis" 2>/dev/null
    python3 -I -B - "${X}/dis" "${hg}" "${phi}" > "${X}/nums" 2>&1 <<'PY'
import re, sys
dis, hg, phi = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
txt = open(dis, encoding="utf-8", errors="replace").read()
def n(h): return len(re.findall(r"\bmov[kn]?\s+[wx]\d+, #0x%s\b" % h, txt))
a, b, c = n("2ee0"), n("132b"), n("ecd5")
ok_hg = (a > 0) if hg == 12000 else (a == 0)
ok_phi = (b + c > 0) if phi == -4907 else (b + c == 0)
print("H_guard %d: 0x2ee0 materialised %d time(s) (%s); phi %d: 0x132b %d, 0xecd5 %d time(s) (%s)" % (hg, a, "as required" if ok_hg else "NOT as required", phi, b, c, "as required" if ok_phi else "NOT as required"))
sys.exit(0 if (ok_hg and ok_phi) else 1)
PY
    if [ $? -eq 0 ]; then echo "  [PASS] ${k}: the numbers core 2 is handed, read from the linked image against F's disassembly - $(cat "${X}/nums")"
    else echo "  [FAIL] ${k}: $(cat "${X}/nums")"; FAIL=1; fi
    # the trace and the call (the second round): D4's trace text and its call through the hook; D5's direct call; no trace text in D1-D3
    ntr=$(grep -ac '\[R0546 TR\]' "${img}"); FOF="$(awk '/<fb_on_frame>:/,/^$/' "${X}/dis")"
    nrb=$(printf '%s\n' "${FOF}" | grep -cE '[[:space:]](blr|br)[[:space:]]+x[0-9]+'); nhk=$(printf '%s\n' "${FOF}" | grep -cE '#208\]')
    case "${dg}" in
        D4) [ "${ntr}" -gt 0 ] && [ "${nhk}" -ge 1 ] && [ "${nrb}" -ge 1 ]; tw=$?;;
        D5) [ "${ntr}" -eq 0 ] && [ "${nhk}" -eq 0 ] && [ "${nrb}" -eq 0 ]; tw=$?;;
        D6|D7|D9|DA|DR) [ "${ntr}" -eq 0 ] && [ "${nhk}" -ge 1 ] && [ "${nrb}" -ge 1 ]; tw=$?;;   # D2's call through the hook, kept
        *)  [ "${ntr}" -eq 0 ]; tw=$?;;
    esac
    if [ -n "${FOF}" ] && [ "${tw}" -eq 0 ]; then echo "  [PASS] ${k}: the trace and the call read back - '[R0546 TR]' in the image ${ntr} time(s); fb_on_frame: ${nhk} load(s) of the hook word (+208), ${nrb} register branch(es)"
    else echo "  [FAIL] ${k}: the trace and the call - '[R0546 TR]' ${ntr}, fb_on_frame hook loads ${nhk}, register branches ${nrb} (fb_on_frame $([ -n "${FOF}" ] && echo found || echo 'NOT found'))"; FAIL=1; fi
    # the scans of every cores flip image (build_flip_images.sh's, unchanged)
    if RPI4_NM="${NM}" RPI4_OBJDUMP="${OD}" bash "${T}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${D}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${D}.bi.log"; then
        echo "  [PASS] ${k}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${D}.bi.log") PASS; $(grep -o '\.bss is [0-9]* bytes (g_machine [0-9]*; bound \[[0-9]*, [0-9]*)' "${D}.bi.log" | head -1))"
    else echo "  [FAIL] ${k}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${D}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_flip_worker.sh" "${elf}" > "${D}.fscan.log" 2>&1; then echo "  [PASS] ${k}: check_flip_worker.sh F1-F10 ($(grep -o 'static chain from smp_flip_worker_main is [0-9]* bytes' "${D}.fscan.log"); census: $(grep -o 'census (image kind [a-z]*): .*' "${D}.fscan.log" | cut -c1-90))"
    else echo "  [FAIL] ${k}: check_flip_worker.sh: $(grep '\[FAIL\]' "${D}.fscan.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_flip_worker.sh" --selftest "${elf}" > "${D}.fscanst.log" 2>&1; then echo "  [PASS] ${k}: check_flip_worker.sh --selftest ($(grep -c 'selftest: mutant' "${D}.fscanst.log") mutants, each failing its rule alone; the identity case passes)"
    else echo "  [FAIL] ${k}: check_flip_worker.sh --selftest: $(grep '\[FAIL\]' "${D}.fscanst.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_den_worker.sh" "${elf}" C > "${D}.w9.log" 2>&1; then echo "  [PASS] ${k}: check_den_worker.sh (kind C), unchanged ($(grep -c '\[PASS\] W9-' "${D}.w9.log") rules)"
    else echo "  [FAIL] ${k}: check_den_worker.sh: $(grep '\[FAIL\]' "${D}.w9.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_den_worker.sh" --selftest "${elf}" C > "${D}.w9st.log" 2>&1; then echo "  [PASS] ${k}: check_den_worker.sh --selftest ($(grep -c 'fails W9-' "${D}.w9st.log") mutants killed, each by its rule alone)"
    else echo "  [FAIL] ${k}: check_den_worker.sh --selftest: $(grep '\[FAIL\]' "${D}.w9st.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_cores_board_structure.sh" "${elf}" > "${D}.cbs.log" 2>&1; then echo "  [PASS] ${k}: check_cores_board_structure.sh ($(grep -c '\[PASS\] S' "${D}.cbs.log") rules)"
    else echo "  [FAIL] ${k}: check_cores_board_structure.sh: $(grep '\[FAIL\]' "${D}.cbs.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    if bash "${T}/tests/check_cores_board_structure.sh" --selftest "${elf}" > "${D}.cbsst.log" 2>&1; then echo "  [PASS] ${k}: check_cores_board_structure.sh --selftest ($(grep -c "selftest: mutant .* fails S" "${D}.cbsst.log") mutants killed)"
    else echo "  [FAIL] ${k}: check_cores_board_structure.sh --selftest: $(grep '\[FAIL\]' "${D}.cbsst.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
    # the last round: D6 and D7 against D2 of this same run
    if [ "${k}" = d6 ] || [ "${k}" = d7 ] || [ "${k}" = d9 ] || [ "${k}" = da ] || [ "${k}" = dr ]; then
        E2="${OUT}/build-r0546-diag-d2/aminds_rpi4_boot.elf"
        RE="${TCBIN}/aarch64-none-elf-readelf"
        "${NM}" -n -S "${E2}" > "${X}/nm2"; "${NM}" -n -S "${elf}" > "${X}/nmk"; "${RE}" -S -W "${E2}" > "${X}/sec2"; "${RE}" -S -W "${elf}" > "${X}/seck"
        if python3 -I -B - "${X}/nm2" "${X}/nmk" "${X}/sec2" "${X}/seck" > "${D}.layout.log" 2>&1 <<'PY'
import re, sys
def syms(p, types):
    r = {}
    for l in open(p):
        f = l.split()
        if len(f) == 4 and f[2] in types: r.setdefault(f[3], []).append((int(f[0], 16), int(f[1], 16)))
        elif len(f) == 3 and f[1] in types: r.setdefault(f[2], []).append((int(f[0], 16), 0))
    return r
def secs(p):
    r = {}
    for l in open(p):
        m = re.match(r"\s*\[\s*\d+\]\s+(\S+)\s+\S+\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)", l)
        if m: r[m.group(1)] = (int(m.group(2), 16), int(m.group(3), 16))
    return r
A, B = syms(sys.argv[1], "bBdD"), syms(sys.argv[2], "bBdD")
d = [(n, A.get(n), B.get(n)) for n in sorted(set(A) | set(B)) if A.get(n) != B.get(n)]
SA, SB = secs(sys.argv[3]), secs(sys.argv[4])
sd = [(n, SA.get(n), SB.get(n)) for n in (".text", ".rodata", ".data", ".bss") if (SA.get(n) or (None, None))[0] != (SB.get(n) or (None, None))[0] or (n != ".text" and SA.get(n) != SB.get(n))]
RA, RB = syms(sys.argv[1], "rR"), syms(sys.argv[2], "rR")
rd = [(n, RA.get(n), RB.get(n)) for n in sorted(set(RA) | set(RB)) if RA.get(n) != RB.get(n)]
print("data symbols (nm b, B, d, D): %d in D2, %d here; %d differ in name, address or size" % (sum(map(len, A.values())), sum(map(len, B.values())), len(d)))
for x in d: print("  DIFF", x)
print("sections .text/.rodata/.data/.bss: %d differ (address; and size but for .text): %s" % (len(sd), sd))
print(".rodata symbols (nm r, R): %d in D2, %d here; %d differ: %s" % (sum(map(len, RA.values())), sum(map(len, RB.values())), len(rd), rd))
for n in (".text.boot", ".text", ".rodata", ".data", ".bss"): print("  %-10s D2 %s here %s" % (n, tuple(hex(v) for v in SA.get(n, ())), tuple(hex(v) for v in SB.get(n, ()))))
sys.exit(0 if not d and not sd else 1)
PY
        then echo "  [PASS] ${k}: THE LAYOUT IS D2's - $(head -1 "${D}.layout.log"); sections at D2's addresses; $(sed -n 3p "${D}.layout.log" | cut -c1-160)"
        else echo "  [FAIL] ${k}: the layout differs from D2's: $(head -3 "${D}.layout.log" | tr '\n' ' ' | cut -c1-300)"; FAIL=1; fi
        if [ "${k}" = d9 ]; then
            # the fourth round: D9's clean, read back from the linked image
            python3 -I -B - "${X}/dis" "${X}/nmk" > "${D}.clean.log" 2>&1 <<'PY'
import re, sys
dis = open(sys.argv[1], encoding="utf-8", errors="replace").read(); nm = open(sys.argv[2]).read()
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
if pn is None or ndc < 1 or nrb != 0 or not reload:
    ok = False; why.append("publication %s: dc cvac %d, register branches %d, stride reload %s" % (pn, ndc, nrb, reload))
inn, ib = body("am_fb_rpi4_init")
if inn is None or len(re.findall(r"\tdc\tcvac,", ib)) < 1 or len(re.findall(r"\tblr\t", ib)) < 1:
    ok = False; why.append("am_fb_rpi4_init's clean lost its hook (%s)" % inn)
idle = body("smp_idle")[1]
if re.search(r"cmp\tx21, #0x3", idle) or re.search(r" am_fd[wp]_", nm):
    ok = False; why.append("a diagnostic unit or core 3's branch is present")
print(("publication %s: %d dc cvac, no register branch, the stride reloaded from g_clean_stride (0x%x) in the loop; am_fb_rpi4_init keeps its hook; no diagnostic unit, core 3 idle" % (pn, ndc, stride)) if ok else "; ".join(why))
sys.exit(0 if ok else 1)
PY
            if [ $? -eq 0 ]; then echo "  [PASS] d9: $(cat "${D}.clean.log")"; else echo "  [FAIL] d9: $(cat "${D}.clean.log")"; FAIL=1; fi
            ROWS="${ROWS}${k^^} ${dd} ${n} \"${SOTA}\" $(stat -c %s "${img}") $(sha256sum "${img}" | cut -d' ' -f1) $(stat -c %s "${elf}") $(sha256sum "${elf}" | cut -d' ' -f1)
"
            continue
        fi
        if [ "${k}" = d6 ]; then OBJ="${D}/CMakeFiles/aminds_rpi4_boot.dir/flip_diag_pace.c.obj"; UNDEF_OK="uart0_tx_flush"; else OBJ="${D}/CMakeFiles/aminds_rpi4_boot.dir/flip_diag_watch.c.obj"; UNDEF_OK=""; fi
        osz="$("${TCBIN}/aarch64-none-elf-size" -A "${OBJ}" 2>/dev/null)"; und="$("${NM}" -u "${OBJ}" 2>/dev/null | awk '{print $2}' | tr '\n' ' ' | sed 's/ $//')"
        dsz="$(printf '%s\n' "${osz}" | awk '$1==".data"||$1==".bss"{s+=$2} $1 ~ /^\.rodata/{s+=$2+1} END{print s+0}')"
        if [ -f "${OBJ}" ] && [ "${dsz}" -eq 0 ] && [ "${und}" = "${UNDEF_OK}" ]; then echo "  [PASS] ${k}: the diagnostic object $(basename "${OBJ}") has no .data, .bss or .rodata byte ($(printf '%s\n' "${osz}" | awk '$1 ~ /^\.text/{printf "%s %s ", $1, $2}')); undefined: '${und}'"
        else echo "  [FAIL] ${k}: the diagnostic object: data/bss/rodata ${dsz}, undefined '${und}' (want '${UNDEF_OK}')"; FAIL=1; fi
        if [ "${k}" = d6 ]; then
            ok6=1; for e in 0 1 2 3; do c=$(grep -cE "[[:space:]]bl[[:space:]]+[0-9a-f]+ <am_fdp_${e}>" "${X}/dis"); [ "${c}" -eq 1 ] || ok6=0; done
            idle3=$(awk '/<smp_idle>:/,/^$/' "${X}/dis" | grep -cE 'cmp[[:space:]]+x21, #0x3')
            if [ "${ok6}" -eq 1 ] && [ "${idle3}" -eq 0 ] && ! grep -q ' am_fdw_' "${X}/nmk"; then echo "  [PASS] d6: one call of each of am_fdp_0..3 (the marker, before and after the publication, after fc_field); core 3 stays in smp_idle (no cmp x21, #3; no am_fdw_ symbol)"
            else echo "  [FAIL] d6: the four sites or core 3's idle loop (sites ok ${ok6}, smp_idle cmp x21 #3 ${idle3})"; FAIL=1; fi
        else
            st=$(awk '$NF=="_stack_top"{print $1}' "${X}/nmk")
            okA=$([ $((16#${st})) -le $((0x1000000)) ] && echo 1 || echo 0)
            okT=$(grep -E '\] \.text ' "${X}/seck" | grep -q ' 0000000000080800 ' && echo 1 || echo 0)
            ncalls=0; miss=""; for e in $(seq 1 14); do c=$(grep -cE "[[:space:]]bl[[:space:]]+[0-9a-f]+ <am_fdw_crumb_${e}>" "${X}/dis"); [ "${c}" -ge 1 ] || miss="${miss} ${e}"; ncalls=$((ncalls + c)); done
            if [ "${okA}" -eq 1 ] && [ "${okT}" -eq 1 ] && [ -z "${miss}" ]; then echo "  [PASS] ${k}: _stack_top 0x${st} below the area (0x1000000-0x1002000); .text still at 0x80800 (.text.boot $(grep -E '\] \.text\.boot ' "${X}/seck" | awk '{print "0x"$7}') bytes); the 14 recorder entries called from core 0 (${ncalls} call sites)"
            else echo "  [FAIL] ${k}: the area or the entries (_stack_top 0x${st} ok ${okA}; .text at 0x80800 ${okT}; entries never called:${miss})"; FAIL=1; fi
            D10F=""; [ "${k}" = d7 ] || D10F="--d10"
            if python3 -I -B "${T}/releases/R0546_Flip_Core/tests/target/check_core3_watch.py" ${D10F} "${X}/dis" "${X}/nmk" > "${D}.c3.log" 2>&1; then echo "  [PASS] ${k}: check_core3_watch.py ${D10F:+--d10 }C1-C$([ -n "${D10F}" ] && echo 9 || echo 7) ($(grep -c '\[PASS\] C' "${D}.c3.log") rules; $(grep -o 'core 3.s chain: .*' "${D}.c3.log" | cut -c1-120))"
            else echo "  [FAIL] ${k}: check_core3_watch.py: $(grep '\[FAIL\]' "${D}.c3.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
            if python3 -I -B "${T}/releases/R0546_Flip_Core/tests/target/check_core3_watch.py" --selftest ${D10F} "${X}/dis" "${X}/nmk" > "${D}.c3st.log" 2>&1; then echo "  [PASS] ${k}: check_core3_watch.py --selftest ${D10F} ($(grep -c 'selftest: mutant' "${D}.c3st.log") mutants, each failing its rule alone; the identity case passes)"
            else echo "  [FAIL] ${k}: check_core3_watch.py --selftest: $(grep '\[FAIL\]' "${D}.c3st.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
            if [ -n "${D10F}" ]; then
                # the fifth round: the call-site table, the link's partition target, the sites' functions
                grep '\[SITE\]' "${D}.c3.log" > "${D}.sites.log"
                okL=$(grep -q -- '--param=lto-min-partition=10775' "${D}/CMakeFiles/aminds_rpi4_boot.dir/link.txt" && echo 1 || echo 0)
                need="mmio_cs mmio_conblk_ad mmio_txfr_len mmio_quiesce dma_produce kbd_input_poll am_audio_rpi4_drain.part.0"; only="hal_wait_cb am_fb_rpi4_fc_publish_closing.constprop.0 mmio_clean mmio_barrier"
                miss=""; for f in ${need}; do grep -q " ${f} (return" "${D}.sites.log" || miss="${miss} ${f}"; done
                for f in ${only}; do if [ "${k}" = da ]; then grep -q " ${f} (return" "${D}.sites.log" || miss="${miss} ${f}"; else grep -q " ${f} (return" "${D}.sites.log" && miss="${miss} +${f}"; fi; done
                if [ "${okL}" -eq 1 ] && [ -z "${miss}" ]; then echo "  [PASS] ${k}: the link carries --param=lto-min-partition=10775; $(wc -l < "${D}.sites.log") pc-crumb call sites ($(basename "${D}").sites.log), in the register reads' functions$([ "${k}" = da ] && echo ' and in hal_wait_cb, the publication'"'"'s clean, mmio_clean and mmio_barrier' || echo ' only (none in hal_wait_cb, the clean, mmio_clean, mmio_barrier)')"
                else echo "  [FAIL] ${k}: the link option (${okL}) or the sites (missing or unexpected:${miss})"; FAIL=1; fi
            fi
        fi
    fi
    ROWS="${ROWS}${k^^} ${dd} ${n} \"${SOTA}\" $(stat -c %s "${img}") $(sha256sum "${img}" | cut -d' ' -f1) $(stat -c %s "${elf}") $(sha256sum "${elf}" | cut -d' ' -f1)
"
done
{
    echo "# R0546 diagnostic kernels (finding B1-HANG, option A; NOT product images) from ${CC}; built $(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "# kernel directory image-name disk kernel8.img-bytes kernel8.img-sha256 elf-bytes elf-sha256"
    printf '%s' "${ROWS}"
} > "${X}/tab"
mkdir -p "${OUT}/build-r0546-tables"; cp "${X}/tab" "${OUT}/build-r0546-tables/diag_images_r0546.txt"
# D1-D5 against the committed table's rows (D1-D3 as built from eb88800e, D4-D5 from ff610562): the same sizes and sha256, kernel8.img and ELF
# [the fourth round: D6 and D7 too, as built from acc0cd23] [the fifth round: D9 too, as built from 4da8513d]
COMMITTED="${T}/releases/R0546_Flip_Core/tests/target/diag_images_r0546.txt"
for k in D1 D2 D3 D4 D5 D6 D7 D9; do
    a="$(grep "^${k} " "${COMMITTED}" | cut -d'"' -f3)"; b="$(grep "^${k} " "${X}/tab" | cut -d'"' -f3)"
    if [ -n "${a}" ] && [ "${a}" = "${b}" ]; then echo "  [PASS] ${k}: sizes and sha256 equal to the committed table's row (${b:1:80}...)"
    else echo "  [FAIL] ${k}: the row differs from the committed table's (committed '${a}', built '${b}')"; FAIL=1; fi
done
echo "--- the kernels (also in ${OUT}/build-r0546-tables/diag_images_r0546.txt)"; sed 's/^/  /' "${X}/tab"
echo "=== $([ "${FAIL}" -eq 0 ] && echo 'ALL CHECKS PASS' || echo 'FAILURES above') ==="
exit "${FAIL}"
