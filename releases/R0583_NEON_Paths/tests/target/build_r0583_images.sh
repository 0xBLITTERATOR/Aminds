#!/usr/bin/env bash
#
# build_r0583_images.sh - R0583 Gate 3 (ADR-0094, RATIFIED by Francesco 2026-12-08, "a: ratifico (Recommended)"; form B, "a: assembly, forma B (Recommended)";
# his Q5 "a: un avvio, guadagno non misurato (Recommended)"; specs/neon_paths.md revision 4, NP-5.4, NP-5.7, NP-6.4, NP-10.4, NP-10.6 (e) (f) (h), NP-14.1;
# R0582's build_r0582_images.sh the pattern, which it does not edit). Model in force: Opus 5.5.
# THE IMAGES OF ONE COMMIT, the ONE boot of the sitting S1 (NP-14.1: ONE F image, R0582's shipped configuration plus the two kernels):
#   r0583-f   the default configure (the shipped USB image: USB host, keyboard, mouse, pads, external drives, the F12 menu, flip core with the cut, cores; and
#             now AMINDS_SIMD_NEON at its default AUTO = ON with SMP), DF0 name Wb13_1.adf (the card's copy of Spooky Town); built TWICE, cmp-identical
#                                                                                                                    folder deliver/kernel8-r0583-f/
#   base-f    from <base-commit> (B = 67965c5d, R0583's base: main with R0581 and R0582 frozen) under R0582's name r0582-f: compared, as INFORMATION, with
#             R0582's shipped image kernel8-r0582-shipped.img (9eedb7df...); the structure reading's second base
#   mw2       the F configure from a scratch clone of <commit> whose src/machine/am_den_neon.S holds a planted `wfe`, `mrs x9, cntvct_el0`, `blr x9` before
#             its ret (MW2, NP-11): its ELF goes to mutate_den_worker_r0583.sh; nothing else kept
#   off       -DAMINDS_SIMD_NEON=OFF (the scalar contract on the board, NP-5.4): no token, no kernel symbol, the boot-image check's scalar rule; nothing kept
# On F: the configure witnesses and the banner tokens (" simd=neon" once, after usb-pad2=on); the kernels' symbols (T, sized) and their callers (bl from the
# replay's and Paula's functions, NP-10.6 (f)); tools/check_rpi4_boot_image.sh with no flag (the caller default: the banner's token, NP-10.6 (e)), with
# --expect-simd neon (the build's own form) and, as the negative control, --expect-simd scalar (must FAIL); tests/check_flip_worker.sh (cores) and its
# --selftest (R0582's image checks, unchanged code: a regression row); mutate_scan_r0583.sh (T-SCAN's mutants on the real image); mutate_den_worker_r0583.sh
# (M0, MW1 on F; MW2 on the planted image); check_cck_structure.sh (R0563, strict with --img) F against ITS pinned base (R0582's F recipe, ELF 2dcf8395...,
# read from CCK_BASE_ELF_DIR, default /home/francesco/aminds-build/r0582-cck-base/a, its sha256 checked) and, as information, against base-f: the verdicts are
# RECORDED (NP-10.6 (f): the hypothesis is DIFFERS in the replay's and Paula's functions only; a DIFFERS is reported, never silently re-based); the delivered
# config.txt (src/hal/rpi4/config.txt with only kernel= changed, an Italian first line naming "R0583 seduta S1") checked by R0581's check_config_r0581.sh.
# From a CLONE at each commit outside every work tree, SOURCE_DATE_EPOCH fixed, the Kickstart ROM by name, read in place (never copied).
# NEVER writes to the delivery directory /home/francesco/aminds-target-images (the coordinator delivers). No Pico image (his "c: non mi serve piu' il Pico").
# Usage: bash build_r0583_images.sh <commit> <base-commit> <out-dir>      (R0583_J = make jobs, default 2)
# safe_rmtree (R0582 F-18): removes ONE absolute path, only if it is under /home/francesco/aminds-build/ (never that root itself), with python3 shutil.rmtree.
safe_rmtree() { python3 -I -B -c 'import os, shutil, sys
p = os.path.realpath(sys.argv[1]); root = "/home/francesco/aminds-build/"
if not p.startswith(root) or p == root.rstrip("/"):
    sys.stderr.write("[WARN] safe_rmtree refuses " + p + " (not under " + root + ")\n"); sys.exit(0)
shutil.rmtree(p, ignore_errors=True)' "$1"; }
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0583_images.sh <commit> <base-commit> <out-dir>}"; BC="${2:?usage}"
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
case "${OUT}" in /home/francesco/aminds-build/*) ;; *) echo "[FAIL] the out-dir must be under /home/francesco/aminds-build/"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}" RPI4_TOOLCHAIN_BIN="${TCBIN}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
SHIPPED_SHA="9eedb7df8378f5fd500b45ae4e74fb1bb544be50d584cae710ef33fc80493262"   # kernel8-r0582-shipped.img (R0582's gate5_freeze.txt)
CCK_BASE_DIR="${CCK_BASE_ELF_DIR:-/home/francesco/aminds-build/r0582-cck-base/a}"
CCK_BASE_ELF_SHA="2dcf8395574e429d1b4310c46001c171e882dce887aaa0a26ac3f70ecb32d1e5"   # check_cck_structure.sh's BASE_ELF (R0582's F recipe)
CCK="${REPO}/releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh"
OBJDUMP="${TCBIN}/aarch64-none-elf-objdump"; NM="${TCBIN}/aarch64-none-elf-nm"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
BB="$(git -C "${REPO}" rev-parse --verify "${BC}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${BC} is not a commit"; exit 2; }
d="${OUT}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${OUT} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
X="$(mktemp -d "${TMPDIR:-/tmp}/images_r0583.XXXXXX")"; trap 'safe_rmtree "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
for s in t b m; do
    case "${s}" in t|m) r="${CC}";; b) r="${BB}";; esac
    git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/${s}" && git -C "${X}/${s}" checkout --quiet --detach "${r}" || { echo "[FAIL] cannot clone ${REPO} at ${r}"; exit 2; }
    [ -z "$(git -C "${X}/${s}" status --porcelain)" ] || { echo "[FAIL] the clone at ${r} is not clean"; exit 2; }
done
# MW2's plant (NP-11): before the sprite kernel's ret, three instructions the core-1 scan's rules 1-3 forbid; the pattern must occur exactly once
python3 -I -B - "${X}/m/src/machine/am_den_neon.S" <<'PY' || { echo "[FAIL] MW2: the planting pattern is not in am_den_neon.S exactly once"; exit 2; }
import sys
p = sys.argv[1]
t = open(p, encoding="utf-8").read()
old = "    umov    w0, v22.b[0]\n    ret\n"
if t.count(old) != 1:
    sys.exit(1)
open(p, "w", encoding="utf-8").write(t.replace(old, "    umov    w0, v22.b[0]\n    wfe\n    mrs     x9, cntvct_el0\n    blr     x9\n    ret\n"))
PY
echo "=== build_r0583_images.sh from ${CC} (base ${BB}); SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; $(aarch64-none-elf-gcc --version | head -1) ==="
sha() { sha256sum "$1" | cut -d' ' -f1; }
build() {   # build <tree> <dir> <name> <extra cmake args...>
    local tr="$1" dd="${OUT}/build/$2" nm="$3"; shift 3
    [ -e "${dd}" ] && safe_rmtree "${dd}"; mkdir -p "${OUT}/build"
    cmake -B "${dd}" -S "${tr}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${tr}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${nm}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $2: $(grep -A2 -m1 'CMake Error' "${dd}.cfg.log" | tail -1)"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0583_J:-2}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $2: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
KS=("-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=Wb13_1.adf")
build "${X}/b" base-f r0582-f "${KS[@]}" || exit 1
got="$(sha "${OUT}/build/base-f/kernel8.img")"
[ "${got}" = "${SHIPPED_SHA}" ] && echo "  [INFO] base-f: sha256 ${got} = kernel8-r0582-shipped.img's (B reproduces the shipped image)" \
    || echo "  [INFO] base-f: sha256 ${got} is NOT kernel8-r0582-shipped.img's ${SHIPPED_SHA:0:16}... (recorded)"
nm="r0583-f"
for n in 1 2; do build "${X}/t" "f-${n}" "${nm}" "${KS[@]}"; done
[ "${FAIL}" -eq 0 ] || { echo "IMAGES: FAIL (a build failed)"; exit 1; }
a="${OUT}/build/f-1"; b="${OUT}/build/f-2"; img="${a}/kernel8.img"; elf="${a}/aminds_rpi4_boot.elf"
cmp "${a}/kernel8.img" "${b}/kernel8.img" && cmp "${elf}" "${b}/aminds_rpi4_boot.elf" \
    && echo "  [PASS] ${nm}: built twice, kernel8.img and ELF cmp-identical (kernel8.img $(sha "${img}"), $(stat -c %s "${img}") B; ELF $(sha "${elf}"))" || { echo "  [FAIL] ${nm}: the two builds differ"; FAIL=1; }
safe_rmtree "${b}"
ban="$(LC_ALL=C grep -aoE 'layout=default[ -~]*' "${img}" | awk '{ if (length($0) > n) { n = length($0); s = $0 } } END { print s }')"
echo "  [INFO] ${nm} banner: ${ban}"
ok=1; for w in "R0583 simd: ON" "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON" "R0578 usb pad2: ON" "R0572 ext drives: ON" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do
    grep -qF -- "${w}" "${a}.cfg.log" || { ok=0; echo "  [INFO] configure witness absent: ${w}"; }
done
printf '%s' "${ban}" | grep -qF " flip-core=on flip-cut=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on usb-pad2=on simd=neon ext-drives=on disk=Wb13_1.adf" || { ok=0; echo "  [INFO] the banner's tail is not the shipped one plus simd=neon"; }
[ "$(printf '%s' "${ban}" | grep -oF ' simd=neon' | wc -l)" = 1 ] || { ok=0; echo "  [INFO] ' simd=neon' is not in the banner exactly once"; }
grep -qaF "board-hash=on" "${img}" && ok=0
grep -qaF "core0-probe=on" "${img}" && ok=0
grep -qaF "${nm}" "${img}" || ok=0
[ "${ok}" = 1 ] && echo "  [PASS] ${nm}: the shipped configure plus the kernels - R0583 simd: ON; USB, drives, flip core with the cut, cores, menu; ' simd=neon' once, after usb-pad2=on; no board-hash, no core-0 probe" \
    || { echo "  [FAIL] ${nm}: a witness is missing or wrong"; FAIL=1; }
# the kernels in the linked ELF: one sized global function each, called by bl from the replay's and Paula's code (NP-10.6 (f): where the edits land)
ok=1
for k in am_den_spr_step_neon am_pa_tap_neon; do
    s="$("${NM}" -S "${elf}" | awk -v k="${k}" '$4 == k && $3 == "T" { print $2 }')"
    [ -n "${s}" ] && [ "$(( 16#${s} ))" -gt 0 ] || { ok=0; echo "  [INFO] ${k}: not one sized T symbol"; continue; }
    callers="$("${OBJDUMP}" -d "${elf}" | awk -v k="<${k}>" '/^[0-9a-f]+ <.*>:$/ { fn = $2 } $0 ~ /\tbl\t/ && index($0, k) { print fn }' | sort | uniq -c | tr -s ' ' | tr '\n' ';')"
    [ -n "${callers}" ] || { ok=0; echo "  [INFO] ${k}: no bl to it in the image"; }
    echo "  [INFO] ${k}: size 0x${s}; called by bl from ${callers}"
done
[ "${ok}" = 1 ] && echo "  [PASS] ${nm}: both kernels are sized global functions of the image, each reached by bl" || { echo "  [FAIL] ${nm}: a kernel symbol or its call"; FAIL=1; }
bic() {   # bic <label> <expect: pass|fail> [flags...]: tools/check_rpi4_boot_image.sh on F
    local lb="$1" want="$2" log="${OUT}/build/bi_$1.log"; shift 2
    RPI4_NM="${NM}" RPI4_OBJDUMP="${OBJDUMP}" RPI4_READELF="${TCBIN}/aarch64-none-elf-readelf" bash "${X}/t/tools/check_rpi4_boot_image.sh" "$@" "${elf}" "${img}" > "${log}" 2>&1
    local rc=$? nf; nf="$(grep -c '\[FAIL\]' "${log}")"
    if [ "${want}" = pass ] && [ "${rc}" = 0 ] && [ "${nf}" = 0 ]; then
        echo "  [PASS] ${nm}: check_rpi4_boot_image.sh ${*:-(no flag)}: $(grep -c '\[PASS\]' "${log}") PASS, 0 FAIL; $(grep -m1 'SIMD rule:' "${log}" | sed 's/^ *//')"
    elif [ "${want}" = fail ] && [ "${rc}" != 0 ] && [ "${nf}" -ge 1 ]; then
        echo "  [PASS] ${nm}: check_rpi4_boot_image.sh $* FAILS as it must (the negative control): $(grep -m1 '\[FAIL\]' "${log}" | sed 's/^ *//' | cut -c1-160)"
    else echo "  [FAIL] ${nm}: check_rpi4_boot_image.sh ${*:-(no flag)} (want ${want}): rc ${rc}, ${nf} FAIL: $(grep -m2 '\[FAIL\]' "${log}" | tr '\n' ' ' | cut -c1-300)"; FAIL=1; fi
}
bic default pass
bic expect_neon pass --expect-simd neon
bic expect_scalar fail --expect-simd scalar
fscan() {   # fscan <label> <elf> <kind> [--selftest]
    local lb="$1" e="$2" k="$3" st="${4:-}" log="${OUT}/build/fscan_$1${4:+_selftest}.log"
    if bash "${X}/t/tests/check_flip_worker.sh" ${st} "${e}" "${k}" > "${log}" 2>&1; then
        echo "  [PASS] ${lb}: tests/check_flip_worker.sh ${st:+--selftest }(${k}): $(grep -c '\[PASS\]' "${log}") PASS, $(tail -1 "${log}")"
    else echo "  [FAIL] ${lb}: tests/check_flip_worker.sh ${st:+--selftest }(${k}): $(grep '\[FAIL\]' "${log}" | head -3 | tr '\n' ' ')"; FAIL=1; fi
}
fscan "${nm}" "${elf}" cores
fscan "${nm}" "${elf}" cores --selftest
if bash "${X}/t/releases/R0583_NEON_Paths/tests/host/mutate_scan_r0583.sh" "${elf}" "${img}" > "${OUT}/build/mutate_scan.log" 2>&1; then
    echo "  [PASS] ${nm}: mutate_scan_r0583.sh (T-SCAN's mutants on the real image): $(grep -c '\[PASS\]' "${OUT}/build/mutate_scan.log") PASS, 0 FAIL; $(tail -1 "${OUT}/build/mutate_scan.log")"
else echo "  [FAIL] ${nm}: mutate_scan_r0583.sh: $(grep '\[FAIL\]' "${OUT}/build/mutate_scan.log" | head -3 | tr '\n' ' ' | cut -c1-400)"; FAIL=1; fi
if build "${X}/m" mw2 r0583-mw2 "${KS[@]}"; then
    if bash "${X}/t/releases/R0583_NEON_Paths/tests/host/mutate_den_worker_r0583.sh" "${elf}" "${OUT}/build/mw2/aminds_rpi4_boot.elf" > "${OUT}/build/mutate_den_worker.log" 2>&1; then
        echo "  [PASS] ${nm}: mutate_den_worker_r0583.sh (M0, MW1 on F; MW2 on the planted image): $(grep -c '\[PASS\]' "${OUT}/build/mutate_den_worker.log") PASS, 0 FAIL"
    else echo "  [FAIL] ${nm}: mutate_den_worker_r0583.sh: $(grep '\[FAIL\]' "${OUT}/build/mutate_den_worker.log" | head -3 | tr '\n' ' ' | cut -c1-400)"; FAIL=1; fi
fi
[ -e "${OUT}/build/mw2" ] && safe_rmtree "${OUT}/build/mw2"
if build "${X}/t" off r0583-off "${KS[@]}" -DAMINDS_SIMD_NEON=OFF; then
    o="${OUT}/build/off"; ok=1
    grep -qF "R0583 simd: OFF" "${o}.cfg.log" || { ok=0; echo "  [INFO] off: no 'R0583 simd: OFF' configure line"; }
    grep -qaF " simd=neon" "${o}/kernel8.img" && { ok=0; echo "  [INFO] off: the token is in the image"; }
    "${NM}" "${o}/aminds_rpi4_boot.elf" | grep -qE ' (am_den_spr_step_neon|am_pa_tap_neon)$' && { ok=0; echo "  [INFO] off: a kernel symbol is in the image"; }
    RPI4_NM="${NM}" RPI4_OBJDUMP="${OBJDUMP}" RPI4_READELF="${TCBIN}/aarch64-none-elf-readelf" bash "${X}/t/tools/check_rpi4_boot_image.sh" "${o}/aminds_rpi4_boot.elf" "${o}/kernel8.img" > "${o}.bi.log" 2>&1 \
        && ! grep -q '\[FAIL\]' "${o}.bi.log" && grep -q 'SIMD rule: scalar' "${o}.bi.log" || { ok=0; echo "  [INFO] off: check_rpi4_boot_image.sh: $(grep -m2 '\[FAIL\]' "${o}.bi.log" | tr '\n' ' ')"; }
    [ "${ok}" = 1 ] && echo "  [PASS] off: -DAMINDS_SIMD_NEON=OFF builds the scalar contract - no token, no kernel symbol, check_rpi4_boot_image.sh's scalar rule PASS; nothing kept" \
        || { echo "  [FAIL] off: the scalar board build"; FAIL=1; }
fi
[ -e "${OUT}/build/off" ] && safe_rmtree "${OUT}/build/off"
cck() {   # cck <label> <candidate dir> <base elf>
    local out="${OUT}/cck_$1.txt" rc v
    bash "${CCK}" --img "$2/kernel8.img" "$3" "$2/aminds_rpi4_boot.elf" > "${out}" 2>&1; rc=$?
    v="$(tail -1 "${out}")"
    case "${rc}" in
        0) echo "  [INFO] check_cck_structure.sh strict, $1: SAME - ${v}";;
        1) echo "  [INFO] check_cck_structure.sh strict, $1: DIFFERS - $(grep -m1 -E '\[(FAIL|DIFFERS)\]' "${out}" | sed 's/^ *//' | cut -c1-160) (NP-10.6 (f): reported, never re-based)";;
        *) echo "  [FAIL] check_cck_structure.sh could not read $1 (rc ${rc}): $(tail -2 "${out}" | tr '\n' ' ')"; FAIL=1;;
    esac
}
if [ -f "${CCK_BASE_DIR}/aminds_rpi4_boot.elf" ] && [ "$(sha "${CCK_BASE_DIR}/aminds_rpi4_boot.elf")" = "${CCK_BASE_ELF_SHA}" ]; then
    cck f_vs_pinned_base "${a}" "${CCK_BASE_DIR}/aminds_rpi4_boot.elf"
else echo "  [FAIL] the pinned structure base ELF (${CCK_BASE_ELF_SHA:0:16}...) is not at ${CCK_BASE_DIR}"; FAIL=1; fi
cck f_vs_base-f "${a}" "${OUT}/build/base-f/aminds_rpi4_boot.elf"
kn="kernel8-${nm}"
f="${OUT}/deliver/${kn}"; [ -e "${f}" ] && safe_rmtree "${f}"; mkdir -p "${f}"
cp "${img}" "${f}/${kn}.img"
{ printf '# R0583 seduta S1: immagine %s (la configurazione di R0582 con i due nuclei NEON, sprite e Paula) - il kernel di questa cartella e'"'"' %s.img (config.txt = src/hal/rpi4/config.txt con solo kernel= cambiato).\n' "${nm}" "${kn}"
  sed "s/^kernel=.*/kernel=${kn}.img/" "${X}/t/src/hal/rpi4/config.txt"; } > "${f}/config.txt"
( cd "${f}" && sha256sum "${kn}.img" config.txt > SHA256SUMS )
diff <(tail -n +2 "${f}/config.txt") <(sed "s/^kernel=.*/kernel=${kn}.img/" "${X}/t/src/hal/rpi4/config.txt") > /dev/null \
    && [ "$(diff <(tail -n +2 "${f}/config.txt") "${X}/t/src/hal/rpi4/config.txt" | grep -c '^[<>]')" = 2 ] \
    && echo "  [PASS] the delivered config.txt is the repository's with only kernel= changed, plus the first comment line" || { echo "  [FAIL] the delivered config.txt differs from the repository's beyond kernel="; FAIL=1; }
if bash "${X}/t/releases/R0581_Full_Height/tests/host/check_config_r0581.sh" "${f}/config.txt" > "${OUT}/build/config_check.log" 2>&1; then
    echo "  [PASS] the delivered config.txt: check_config_r0581.sh ($(grep -c '\[PASS\]' "${OUT}/build/config_check.log") PASS; max_framebuffer_height=1500 present)"
else echo "  [FAIL] the delivered config.txt: $(grep '\[FAIL\]' "${OUT}/build/config_check.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
echo "  ${nm} (${kn}): $(stat -c %s "${f}/${kn}.img") bytes; SHA256SUMS: $(tr '\n' ';' < "${f}/SHA256SUMS")"
[ "${FAIL}" -eq 0 ] && echo "IMAGES: ALL CHECKS PASS (in ${OUT}; nothing written to the delivery directory)" || echo "IMAGES: FAIL"
exit ${FAIL}
