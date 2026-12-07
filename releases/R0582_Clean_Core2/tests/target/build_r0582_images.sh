#!/usr/bin/env bash
#
# build_r0582_images.sh - R0582 Gate 3 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; the late-field rule L1; specs/clean_core2.md
# revision 3, CC-14.3, CC-15.3, CC-15.7, CC-15.9, CC-15.11, CC-17.1; R0581's build_r0581_images.sh the pattern, which it does not edit). Model in force: Opus 5.5.
# THE IMAGES OF ONE COMMIT, the ONE boot of the sitting S1 (CC-17.1: ONE F image, R0581's tall frame AND R0582's clean on core 2):
#   r0582-f   the default configure (the shipped USB image: USB host, keyboard, mouse, pads, external drives, the F12 menu, flip core with the cut, cores), DF0 name
#             Wb13_1.adf (the card's copy of Spooky Town); built TWICE, cmp-identical                                               folder deliver/kernel8-r0582-f/
#   base-f    from <base-commit> (B = 7bd62868, R0581's head) under R0581's S2 name r0581-f2: compared, as INFORMATION, with R0581's S2 image kernel8-r0581-f2.img
#             (969d61d9...); the structure reading's second base
#   cutoff    -DAMINDS_FLIP_CUT=OFF (the cut-off started mode, CC-9.2; R0546's G and M recipes, identical in this tree: their VSYNC options are at their defaults):
#             built for the F1-F11 scan only, nothing kept
#   cal       -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON -DAMINDS_SMP=ON (the calibration image; no ROM): the F1-F11 scan only (kind cal), nothing kept
#   p-compile -DAMINDS_USB_HOST=OFF (the RP2040 recipe), COMPILE-ONLY (CC-15.11; his "c: non mi serve piu' il Pico": no P image): nothing kept
# On every flip ELF: tests/check_flip_worker.sh (F1-F11, CC-15.7) and, on F, its --selftest (B1-B8b with the older mutants); on F and cutoff the PUBLICATION scan
# (CC-15.3): every am_fb_rpi4_fc_publish_closing* symbol of the ELF holds no `dc` instruction and no `bl fb_clean_lines*`, exactly one `dsb sy`, the counter read
# `mrs ... cntpct_el0` after it; fw_clean is one symbol holding the image's flip-worker `dc cvac`s. tools/check_rpi4_boot_image.sh; the configure witnesses and
# the banner tokens; the boot-line literals in the image; check_cck_structure.sh (R0563, strict with --img) F against ITS pinned base (R0580's F Spooky image,
# ELF d474156a..., read from CCK_BASE_ELF_DIR, default /home/francesco/aminds-build/r0580-cck-base/a, its sha256 checked) and, as information, against base-f;
# the verdicts are RECORDED (CC-14.3: SAME is the hypothesis, a DIFFERS is cited by the run sheet, not a failure of this script); the delivered config.txt
# (src/hal/rpi4/config.txt with only kernel= changed, an Italian first line naming "R0582 seduta S1") checked by R0581's check_config_r0581.sh.
# From a CLONE at each commit outside every work tree, SOURCE_DATE_EPOCH fixed, the Kickstart ROM and the diskette by name, read in place (never copied).
# NEVER writes to the delivery directory /home/francesco/aminds-target-images (the coordinator delivers).
# Usage: bash build_r0582_images.sh <commit> <base-commit> <out-dir>      (R0582_J = make jobs, default 2)
# F-18 (Gate 5): no rm on a variable. safe_rmtree removes ONE absolute path, only if it is under /home/francesco/aminds-build/ (never that root itself),
# with python3 shutil.rmtree; a refused path is reported and left alone.
safe_rmtree() { python3 -I -B -c 'import os, shutil, sys
p = os.path.realpath(sys.argv[1]); root = "/home/francesco/aminds-build/"
if not p.startswith(root) or p == root.rstrip("/"):
    sys.stderr.write("[WARN] safe_rmtree refuses " + p + " (not under " + root + ")\n"); sys.exit(0)
shutil.rmtree(p, ignore_errors=True)' "$1"; }
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
C="${1:?usage: build_r0582_images.sh <commit> <base-commit> <out-dir>}"; BC="${2:?usage}"
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
export SOURCE_DATE_EPOCH="${SOURCE_DATE_EPOCH:-1795003200}"
S2_SHA="969d61d93a3347cd4216a66a2c69280047144236deb1e5e1d55c861658321687"   # kernel8-r0581-f2.img (R0581's sitting S2, run_sheet_s2.txt:31)
CCK_BASE_DIR="${CCK_BASE_ELF_DIR:-/home/francesco/aminds-build/r0580-cck-base/a}"
CCK_BASE_ELF_SHA="d474156ace019422bd9edcca9c7da50dc59628737eeb712da3d37c5c474eab2c"   # check_cck_structure.sh's BASE_ELF (R0580's F Spooky image)
CCK="${REPO}/releases/R0563_Eon_Interrupt_Sampling/tests/target/check_cck_structure.sh"
OBJDUMP="${TCBIN}/aarch64-none-elf-objdump"; NM="${TCBIN}/aarch64-none-elf-nm"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
CC="$(git -C "${REPO}" rev-parse --verify "${C}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${C} is not a commit of ${REPO}"; exit 2; }
BB="$(git -C "${REPO}" rev-parse --verify "${BC}^{commit}" 2>/dev/null)" || { echo "[FAIL] ${BC} is not a commit"; exit 2; }
d="${OUT}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${OUT} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
X="$(mktemp -d "${TMPDIR:-/tmp}/images_r0582.XXXXXX")"; trap 'safe_rmtree "${X}"' EXIT
d="${X}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] the scratch directory ${X} is inside a work tree (${d})"; exit 2; }; d="$(dirname "${d}")"; done
for s in t b; do
    case "${s}" in t) r="${CC}";; b) r="${BB}";; esac
    git clone --quiet --no-hardlinks --no-checkout "${REPO}" "${X}/${s}" && git -C "${X}/${s}" checkout --quiet --detach "${r}" || { echo "[FAIL] cannot clone ${REPO} at ${r}"; exit 2; }
    [ -z "$(git -C "${X}/${s}" status --porcelain)" ] || { echo "[FAIL] the clone at ${r} is not clean"; exit 2; }
done
echo "=== build_r0582_images.sh from ${CC} (base ${BB}); SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; $(aarch64-none-elf-gcc --version | head -1) ==="
sha() { sha256sum "$1" | cut -d' ' -f1; }
build() {   # build <tree> <dir> <name> <extra cmake args...>
    local tr="$1" dd="${OUT}/build/$2" nm="$3"; shift 3
    [ -e "${dd}" ] && safe_rmtree "${dd}"; mkdir -p "${OUT}/build"
    cmake -B "${dd}" -S "${tr}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${tr}/tools/rpi4-baremetal.toolchain.cmake" "-DAMINDS_IMAGE_NAME=${nm}" "$@" > "${dd}.cfg.log" 2>&1 \
        || { echo "  [FAIL] configure $2: $(grep -A2 -m1 'CMake Error' "${dd}.cfg.log" | tail -1)"; FAIL=1; return 1; }
    nice -n 19 cmake --build "${dd}" -j"${R0582_J:-2}" > "${dd}.build.log" 2>&1 || { echo "  [FAIL] build $2: $(grep -m1 -E 'error' "${dd}.build.log")"; FAIL=1; return 1; }
}
KS=("-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_DISK_IMAGE=Wb13_1.adf")
build "${X}/b" base-f r0581-f2 "${KS[@]}" || exit 1
got="$(sha "${OUT}/build/base-f/kernel8.img")"
[ "${got}" = "${S2_SHA}" ] && echo "  [INFO] base-f: sha256 ${got} = R0581's S2 image kernel8-r0581-f2.img's (B reproduces the image R0581's S2 sat)" \
    || echo "  [INFO] base-f: sha256 ${got} is NOT R0581's S2 image's ${S2_SHA:0:16}... (B is not the commit S2 was built from, or a build difference: recorded)"
nm="r0582-f"
for n in 1 2; do build "${X}/t" "f-${n}" "${nm}" "${KS[@]}"; done
[ "${FAIL}" -eq 0 ] || { echo "IMAGES: FAIL (a build failed)"; exit 1; }
a="${OUT}/build/f-1"; b="${OUT}/build/f-2"; img="${a}/kernel8.img"; elf="${a}/aminds_rpi4_boot.elf"
cmp "${a}/kernel8.img" "${b}/kernel8.img" && cmp "${elf}" "${b}/aminds_rpi4_boot.elf" \
    && echo "  [PASS] ${nm}: built twice, kernel8.img and ELF cmp-identical (kernel8.img $(sha "${img}"), $(stat -c %s "${img}") B; ELF $(sha "${elf}"))" || { echo "  [FAIL] ${nm}: the two builds differ"; FAIL=1; }
safe_rmtree "${b}"
ban="$(LC_ALL=C grep -aoE 'layout=default[ -~]*' "${img}" | awk '{ if (length($0) > n) { n = length($0); s = $0 } } END { print s }')"
echo "  [INFO] ${nm} banner: ${ban}"
ok=1
for w in "[R0582] picture clean: core 2, rule L1, base=0x" ", len=" ", stride=" "WARNING flip-span: a published buffer index outside the grant, no clean run, nothing posted" "refused (clean range)" " fcl=" " fcmax=" \
         "[R0581] presented area: " "[R0546] flip core: grant "; do
    grep -qaF -- "${w}" "${img}" || { ok=0; echo "  [INFO] literal absent: ${w}"; }
done
[ "${ok}" = 1 ] && echo "  [PASS] ${nm}: the boot line's, the status line's and the warning's literals ([R0582] picture clean, fcl, fcmax, flip-span, the refusal; R0581's and R0546's lines) are in the image" || { echo "  [FAIL] ${nm}: a literal is missing"; FAIL=1; }
ok=1; for w in "R0568 usb host: ON" "R0573 usb kbd: ON" "R0574 usb ptr: ON" "R0576 usb pad: ON" "R0578 usb pad2: ON" "R0572 ext drives: ON" "R0546 flip: ON, cut: ON, cal: OFF" "R0542 cores: ON" "R0564 disk menu: ON"; do grep -qF -- "${w}" "${a}.cfg.log" || ok=0; done
printf '%s' "${ban}" | grep -qF " flip-core=on flip-cut=on disk-menu=on usb-host=on usb-kbd=on usb-ptr=on usb-pad=on usb-pad2=on ext-drives=on disk=Wb13_1.adf" || ok=0
grep -qaF "board-hash=on" "${img}" && ok=0
grep -qaF "core0-probe=on" "${img}" && ok=0
grep -qaF "${nm}" "${img}" || ok=0
[ "${ok}" = 1 ] && echo "  [PASS] ${nm}: the shipped configure - USB, drives, flip core with the cut, cores, menu; no board-hash, no core-0 probe" || { echo "  [FAIL] ${nm}: a witness is missing or wrong"; FAIL=1; }
if RPI4_NM="${NM}" RPI4_OBJDUMP="${OBJDUMP}" bash "${X}/t/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${OUT}/build/${nm}.bi.log" 2>&1 && ! grep -q '\[FAIL\]' "${OUT}/build/${nm}.bi.log"; then
    echo "  [PASS] ${nm}: tools/check_rpi4_boot_image.sh ($(grep -c '\[PASS\]' "${OUT}/build/${nm}.bi.log") PASS, 0 FAIL)"
else echo "  [FAIL] ${nm}: tools/check_rpi4_boot_image.sh: $(grep '\[FAIL\]' "${OUT}/build/${nm}.bi.log" | head -2 | tr '\n' ' ')"; FAIL=1; fi
dccount() {   # dccount <elf> <function>: the dc instructions of one function
    "${OBJDUMP}" -d --disassemble="$2" "$1" | awk -F'\t' 'NF >= 3 && $3 ~ /^dc/ { n++ } END { print n + 0 }'
}
pubinline() {   # pubinline <label> <elf> <reference elf>: CC-15.3 on an ELF whose LTO link INLINED the publication (Gate 3's finding: the cut-off kind's one
    # caller is fc_cut_publish, itself inlined). The publication's own instructions are found by their signature - isb; mrs cntpct_el0 (the stamp,
    # am_fb_rpi4.c) with a dsb sy among the 7 instructions before the isb, followed within 32 instructions by the stlr of head (fc0_publish) - which must
    # occur exactly once in the image (the same signature finds R0581's inlined publication, whose dsb sy ends its clean loop: the negative control,
    # notes); then (a) the 48 instructions before the stamp and those up to the stlr hold no dc and no bl fb_clean_lines*;
    # (b) the function holding it has as many dc instructions as the same function in the reference ELF (F, where the publication is its own symbol,
    # scanned above): the publication's text is the same source in both kinds (no #ifdef inside it), so inlining it added no clean.
    local lb="$1" e="$2" ref="$3" hits fn n m ok=1
    hits="$("${OBJDUMP}" -d "${e}" | awk -F'\t' '
        /^[0-9a-f]+ <.*>:$/ { fn = $0; sub(/^[0-9a-f]+ </, "", fn); sub(/>:$/, "", fn); n = 0; s = 0; next }
        NF >= 3 { n++; ins[n] = $3 " " $4
                  if (n >= 2 && ins[n] ~ /^mrs .*cntpct_el0/ && ins[n-1] ~ /^isb/) { d = 0; for (i = n - 8; i < n - 1; i++) if (i > 0 && ins[i] ~ /^dsb[ \t]+sy/) d = 1; if (d) { s = n; f = fn } }
                  if (s && n - s <= 32 && ins[n] ~ /^stlr/) { st = n; bad = 0
                      for (i = (s > 48 ? s - 48 : 1); i < s; i++) if (ins[i] ~ /^dc/ || ins[i] ~ /^bl.*<fb_clean_lines/) bad = 1
                      for (i = s; i <= n; i++) if (ins[i] ~ /^dc/ || ins[i] ~ /^bl.*<fb_clean_lines/) bad = 1
                      print f "\t" bad; s = 0 }
                  if (s && n - s > 32) s = 0 }')"
    n="$(printf '%s\n' "${hits}" | grep -c .)"
    if [ "${n}" != 1 ]; then echo "  [FAIL] ${lb}: the inlined publication's signature found ${n} times (want 1): ${hits//$'\n'/; }"; FAIL=1; return; fi
    fn="${hits%%$'\t'*}"; [ "${hits##*$'\t'}" = 0 ] || { ok=0; echo "  [INFO] ${lb}: a dc or an fb_clean_lines call beside the inlined publication in ${fn}"; }
    n="$(dccount "${e}" "${fn}")"; m="$(dccount "${ref}" "${fn}")"
    [ "${n}" = "${m}" ] || { ok=0; echo "  [INFO] ${lb}: ${fn} holds ${n} dc here and ${m} in the reference ELF"; }
    [ "$("${NM}" "${e}" | awk '$3 ~ /^fw_clean(\.|$)/' | wc -l)" = 1 ] || { ok=0; echo "  [INFO] ${lb}: fw_clean is not one symbol"; }
    [ "${ok}" = 1 ] && echo "  [PASS] ${lb}: the publication is INLINED into ${fn} (no symbol of its own): its signature once, no dc and no fb_clean_lines call beside it, ${fn} holds ${n} dc as in F's ${fn} (${m}); fw_clean is one symbol (CC-15.3 on the ELF)" \
        || { echo "  [FAIL] ${lb}: the inlined publication scan"; FAIL=1; }
}
pubscan() {   # pubscan <label> <elf> [<reference elf>]: CC-15.3 on the linked ELF
    local lb="$1" e="$2" syms s n ok=1 dis
    syms="$("${NM}" "${e}" | awk '$3 ~ /^am_fb_rpi4_fc_publish_closing(\.|$)/ { print $3 }')"
    if [ -z "${syms}" ]; then
        if [ -n "${3:-}" ]; then pubinline "${lb}" "${e}" "$3"; return; fi
        echo "  [FAIL] ${lb}: no am_fb_rpi4_fc_publish_closing symbol in the ELF (inlined: the publication scan cannot see it)"; FAIL=1; return
    fi
    for s in ${syms}; do
        dis="$("${OBJDUMP}" -d --disassemble="${s}" "${e}" | awk -F'\t' 'NF >= 3 { print $3 "\t" $4 }')"
        n="$(printf '%s\n' "${dis}" | grep -cE '^dc[[:space:]]')"; [ "${n}" = 0 ] || { ok=0; echo "  [INFO] ${lb}: ${s} holds ${n} dc instructions"; }
        printf '%s\n' "${dis}" | grep -qE '^bl[[:space:]].*<fb_clean_lines' && { ok=0; echo "  [INFO] ${lb}: ${s} calls fb_clean_lines*"; }
        n="$(printf '%s\n' "${dis}" | grep -cE '^dsb[[:space:]]+sy')"; [ "${n}" = 1 ] || { ok=0; echo "  [INFO] ${lb}: ${s} holds ${n} dsb sy (want 1)"; }
        printf '%s\n' "${dis}" | awk '/^dsb[[:space:]]+sy/ { d = 1 } d && /^mrs[[:space:]].*cntpct_el0/ { m = 1 } END { exit !(m) }' || { ok=0; echo "  [INFO] ${lb}: ${s}: no cntpct_el0 read after the dsb sy"; }
    done
    n="$("${NM}" "${e}" | awk '$3 ~ /^fw_clean(\.|$)/' | wc -l)"
    [ "${n}" = 1 ] || { ok=0; echo "  [INFO] ${lb}: ${n} fw_clean symbols (want 1)"; }
    [ "${ok}" = 1 ] && echo "  [PASS] ${lb}: the publication (${syms//$'\n'/ }) holds no dc and no fb_clean_lines call, one dsb sy before the counter read; fw_clean is one symbol (CC-15.3 on the ELF)" \
        || { echo "  [FAIL] ${lb}: the publication scan"; FAIL=1; }
}
fscan() {   # fscan <label> <elf> <kind> [--selftest]
    local lb="$1" e="$2" k="$3" st="${4:-}" log="${OUT}/build/fscan_$1${4:+_selftest}.log"
    if bash "${X}/t/tests/check_flip_worker.sh" ${st} "${e}" "${k}" > "${log}" 2>&1; then
        echo "  [PASS] ${lb}: tests/check_flip_worker.sh ${st:+--selftest }(${k}): $(grep -c '\[PASS\]' "${log}") PASS, $(tail -1 "${log}")"
    else echo "  [FAIL] ${lb}: tests/check_flip_worker.sh ${st:+--selftest }(${k}): $(grep '\[FAIL\]' "${log}" | head -3 | tr '\n' ' ')"; FAIL=1; fi
}
pubscan "${nm}" "${elf}"
fscan "${nm}" "${elf}" cores
fscan "${nm}" "${elf}" cores --selftest
if build "${X}/t" cutoff r0582-cutoff "${KS[@]}" -DAMINDS_FLIP_CUT=OFF; then
    grep -qF "R0546 flip: ON, cut: OFF, cal: OFF" "${OUT}/build/cutoff.cfg.log" && echo "  [PASS] cutoff: configured flip ON, cut OFF ($(grep -c 'warning:' "${OUT}/build/cutoff.build.log") warnings)" || { echo "  [FAIL] cutoff: the configure witness"; FAIL=1; }
    pubscan cutoff "${OUT}/build/cutoff/aminds_rpi4_boot.elf" "${elf}"
    fscan cutoff "${OUT}/build/cutoff/aminds_rpi4_boot.elf" cores
fi
[ -e "${OUT}/build/cutoff" ] && safe_rmtree "${OUT}/build/cutoff"
if build "${X}/t" cal r0582-cal -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CAL=ON -DAMINDS_SMP=ON; then
    fscan cal "${OUT}/build/cal/aminds_rpi4_boot.elf" cal
fi
[ -e "${OUT}/build/cal" ] && safe_rmtree "${OUT}/build/cal"
if build "${X}/t" p-compile r0582-p-compile "${KS[@]}" -DAMINDS_USB_HOST=OFF; then
    echo "  [PASS] p-compile: -DAMINDS_USB_HOST=OFF configures and builds with the tree's flags ($(grep -c 'warning:' "${OUT}/build/p-compile.build.log") warnings); nothing kept"
fi
[ -e "${OUT}/build/p-compile" ] && safe_rmtree "${OUT}/build/p-compile"
cck() {   # cck <label> <candidate dir> <base elf>
    local out="${OUT}/cck_$1.txt" rc v
    bash "${CCK}" --img "$2/kernel8.img" "$3" "$2/aminds_rpi4_boot.elf" > "${out}" 2>&1; rc=$?
    v="$(tail -1 "${out}")"
    case "${rc}" in
        0) echo "  [INFO] check_cck_structure.sh strict, $1: SAME - ${v}";;
        1) echo "  [INFO] check_cck_structure.sh strict, $1: DIFFERS - $(grep -m1 -E '\[(FAIL|DIFFERS)\]' "${out}" | sed 's/^ *//' | cut -c1-160) (cited by the run sheet, CC-14.3)";;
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
{ printf '# R0582 seduta S1: immagine %s (il quadro alto 784 x 572 di R0581 e la pulizia sul core 2, regola L1) - il kernel di questa cartella e'"'"' %s.img (config.txt = src/hal/rpi4/config.txt con solo kernel= cambiato).\n' "${nm}" "${kn}"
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
