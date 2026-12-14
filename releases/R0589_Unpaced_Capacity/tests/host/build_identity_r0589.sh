#!/usr/bin/env bash
#
# build_identity_r0589.sh - R0589 Gate 3, AT-3 with AT-2, AT-2b, AT-4 and AT-7 on the images it builds (ADR-0095 D1, D3, D6, RATIFIED by Francesco 2026-12-14; specs/unpaced_capacity.md
# revision 2, AU-1, AU-3, AU-4, AU-9, F3, F5, F7, F20). Model in force: Opus 5.5. A release-local adaptation of R0576's and R0578's build_identity scripts (not edited): R0566's
# differential method. B = the base, R = the candidate; each image built at B and at R from a `git archive` into the SAME build-directory paths (one image name per configuration
# at both sides), SOURCE_DATE_EPOCH=1795003200, nice -n 19, the toolchain from ~/.local/opt, the ROM read in place; nothing is written to /home/francesco/aminds-target-images
# (the shipped file is READ only, to cmp against).
#   U   THE UNCHANGED SET: every current image, the option OFF, kernel8.img and aminds_rpi4_boot.elf cmp-identical at B and R (the hash images with any 40-hex build identity
#       normalised, ADR-0084 D16.3): F (the shipped recipe under the shipped image's build name), rp (-DAMINDS_USB_HOST=OFF), H, W, K, core0, usbprobe, C (flip core off),
#       M (cut off), boot (the bare boot image), xduart, menuuart, kbdonly, ptronly, pad2off, xdoff, menuoff, simdoff, HU (the hash image with the USB options typed);
#       on every U image at R: the configure line "R0589 unpaced: OFF", the cache AMINDS_UNPACED:BOOL=OFF, no "unpaced=on" in the image (check_not_shipped_r0589.sh exit 0)
#   SHIP (F5, AU-9) R's F has the sha256 of the shipped image OF THE COMMIT BUILT AT, read from R's STATE_OF_THE_ART_MILESTONE_STATE.md ("What ships"), and is cmp-identical to the
#       delivered file when it is present; a mismatch STOPS the release (the question returns to him)
#   X   THE CHANGED SET, at R only: Usota (-DAMINDS_UNPACED=ON, r0590-u-sota, State of the Art's diskette) and its OFF twin Fsota (the same recipe without the option, r0590-f):
#       Usota's banner is Fsota's with " unpaced=on" after "flip-cut=on" (AU-4), its configure says "R0589 unpaced: ON"; the delivery guard REFUSES Usota (exit 1) and passes
#       R's F and Fsota (exit 0) (AT-4, F7); AT-2 and AT-2b (check_elf_r0589.py --on Usota --off Fsota); AT-7 (tools/check_rpi4_boot_image.sh on Usota, the banner's rule)
#   V   the frozen view (tests/r0542_frozen_view.py) of the board CMakeLists at R equals B's (R0589's layer off at R only, R0589_DECLARED); main.c's OFF view at R equals B's
#       (no main.c layer: F6); `git diff --name-only B R -- src include tools firmware reference` names only src/hal/rpi4/CMakeLists.txt and src/hal/rpi4/main.c
# Output: <out-dir>/identity_record.txt (and B/, R/ with each image and its logs). --only "<cfgs>" restricts the configurations.
# Usage: bash build_identity_r0589.sh <B> <R> <out-dir> [--only "<cfgs>"]       (R0589_J = make jobs, default 3; SHIP_NAME overrides the shipped build name)
set -u
export LC_ALL=C
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
BC="$(git -C "${REPO}" rev-parse --verify "${1:?usage: build_identity_r0589.sh <B> <R> <out-dir> [--only <cfgs>]}^{commit}")" || exit 2
RC="$(git -C "${REPO}" rev-parse --verify "${2:?usage}^{commit}")" || exit 2
mkdir -p "${3:?usage}"; OUT="$(cd "$3" && pwd)"; shift 3
ONLY=""; [ "${1:-}" = --only ] && ONLY=" $2 "
case "${OUT}" in /home/francesco/aminds-target-images*) echo "[FAIL] the out-dir may not be the delivery directory"; exit 2;; esac
export SOURCE_DATE_EPOCH=1795003200
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
J="${R0589_J:-3}"
W="${TMPDIR:-/tmp}/r0589-identity"; T="${W}/t"
FAIL=0
exec > >(tee "${OUT}/identity_record.txt") 2>&1
pass() { echo "  [PASS] $*"; }
fail() { echo "  [FAIL] $*"; FAIL=1; }
info() { echo "  [INFO] $*"; }
d="${W}"; while [ "${d}" != / ]; do [ -e "${d}/.git" ] && { echo "[FAIL] ${W} is inside a work tree (${d}/.git)"; exit 2; }; d="$(dirname "${d}")"; done
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not on PATH"; exit 2; }
# SHIP: the shipped image of R, read from R's state file (F5: no fixed file named anywhere)
SHIP_LINE="$(git -C "${REPO}" show "${RC}:STATE_OF_THE_ART_MILESTONE_STATE.md" | grep -m1 '^- \*\*What ships\.\*\*')"
SHIP_IMG="$(echo "${SHIP_LINE}" | grep -oE 'kernel8-r[0-9]{4}-shipped\.img' | head -1)"
SHIP_SHA="$(echo "${SHIP_LINE}" | grep -oE 'sha256 `?[0-9a-f]{64}' | head -1 | grep -oE '[0-9a-f]{64}')"
SHIP_REL="$(echo "${SHIP_IMG}" | grep -oE 'r[0-9]{4}')"
SHIP_NAME="${SHIP_NAME:-${SHIP_REL}-f}"
SHIP_FILE="/home/francesco/aminds-target-images/kernel8-${SHIP_REL}-shipped/${SHIP_IMG}"
[ -n "${SHIP_IMG}" ] && [ -n "${SHIP_SHA}" ] || { echo "[FAIL] R's state file names no shipped image with its sha256 in its 'What ships' line"; exit 2; }
UCFGS="F rp H W K core0 usbprobe C M boot xduart menuuart kbdonly ptronly pad2off xdoff menuoff simdoff HU"
XCFGS="Usota Fsota"
SOTA="State of the Art (Spaceballs).adf"
want() { [ -z "${ONLY}" ] && return 0; case "${ONLY}" in *" $1 "*) return 0;; esac; return 1; }
clean() {   # only this script's own scratch: ${TMPDIR}/r0589-identity/t and its build-<cfg> directories, by name (no glob)
    local c
    case "${W}" in */r0589-identity) ;; *) return 0;; esac
    [ -e "${T}" ] && rm -r -- "${T}"
    for c in ${UCFGS} ${XCFGS}; do [ -e "${W}/build-${c}" ] && rm -r -- "${W}/build-${c}"; done
    return 0
}
trap clean EXIT
pi() {   # pi <side> <cfg> <cmake args...>
    local s="$1" c="$2"; shift 2
    want "${c}" || return 0
    local b="${W}/build-${c}" o="${OUT}/${s}/${c}"
    mkdir -p "${o}"
    if cmake -B "${b}" -S "${T}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${T}/tools/rpi4-baremetal.toolchain.cmake" "$@" > "${o}/cfg.log" 2>&1; then
        cp "${b}/CMakeCache.txt" "${o}/CMakeCache.txt"
        if nice -n 19 cmake --build "${b}" -j"${J}" > "${o}/build.log" 2>&1; then
            cp "${b}/kernel8.img" "${b}/aminds_rpi4_boot.elf" "${o}/"; info "${s} ${c}: built"
        else fail "${s} ${c}: the build failed (${o}/build.log: $(grep -m1 -E 'error|undefined' "${o}/build.log" | cut -c1-160))"; fi
    else echo "refused" > "${o}/refused"; info "${s} ${c}: the configure refused ($(grep -A3 'CMake Error' "${o}/cfg.log" | tr '\n' ' ' | grep -oE 'R0[0-9]{3}: [^.]*' | head -1 | cut -c1-140))"; fi
}
side() {
    local s="$1" c="$2" R="-DAMINDS_KICKSTART_ROM=${ROM}" D="-DAMINDS_DISK_IMAGE=Wb13_1.adf"
    local H="-DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF -DAMINDS_BOARD_HASH=ON -DAMINDS_SMP_CORES=ON"
    local U4="-DAMINDS_USB_HOST=ON -DAMINDS_USB_KBD=ON -DAMINDS_USB_PTR=ON -DAMINDS_USB_PAD=ON"
    clean; mkdir -p "${T}"
    git -C "${REPO}" archive "${c}" | tar -x -C "${T}" || { echo "[FAIL] git archive ${c}"; exit 2; }
    echo "=== ${s} = ${c} extracted into ${T} ==="
    # shellcheck disable=SC2086
    {
    pi "${s}" F        -DAMINDS_IMAGE_NAME="${SHIP_NAME}" "${R}" "${D}"
    pi "${s}" rp       -DAMINDS_IMAGE_NAME=r0589-tid-rp "${R}" "${D}" -DAMINDS_USB_HOST=OFF
    pi "${s}" H        -DAMINDS_IMAGE_NAME=r0589-tid-h "${R}" "${D}" ${H}
    pi "${s}" W        -DAMINDS_IMAGE_NAME=r0589-tid-w "${R}" "${D}" ${H} -DAMINDS_CORES_FORCE_WAIT=ON
    pi "${s}" K        -DAMINDS_IMAGE_NAME=r0589-tid-k "${R}" "${D}" -DAMINDS_SMP_CORES=ON -DAMINDS_CORES_K=ON
    pi "${s}" core0    -DAMINDS_IMAGE_NAME=r0589-tid-c0 "${R}" "${D}" -DAMINDS_CORE0_PROBE=ON
    pi "${s}" usbprobe -DAMINDS_IMAGE_NAME=r0589-tid-up "${R}" "${D}" -DAMINDS_USB_PROBE=ON
    pi "${s}" C        -DAMINDS_IMAGE_NAME=r0589-tid-c "${R}" "${D}" -DAMINDS_FLIP_CORE=OFF
    pi "${s}" M        -DAMINDS_IMAGE_NAME=r0589-tid-m "${R}" "${D}" -DAMINDS_FLIP_CORE=ON -DAMINDS_FLIP_CUT=OFF
    pi "${s}" boot
    pi "${s}" xduart   -DAMINDS_IMAGE_NAME=r0589-tid-xd "${R}" "${D}" -DAMINDS_EXT_DRIVES=OFF -DAMINDS_USB_HOST=OFF
    pi "${s}" menuuart -DAMINDS_IMAGE_NAME=r0589-tid-mn "${R}" "${D}" -DAMINDS_DISK_MENU=OFF -DAMINDS_USB_HOST=OFF
    pi "${s}" kbdonly  -DAMINDS_IMAGE_NAME=r0589-tid-kb "${R}" "${D}" -DAMINDS_USB_PTR=OFF
    pi "${s}" ptronly  -DAMINDS_IMAGE_NAME=r0589-tid-pt "${R}" "${D}" -DAMINDS_USB_PAD=OFF
    pi "${s}" pad2off  -DAMINDS_IMAGE_NAME=r0589-tid-p2 "${R}" "${D}" -DAMINDS_USB_PAD2=OFF
    pi "${s}" xdoff    -DAMINDS_IMAGE_NAME=r0589-tid-xo "${R}" "${D}" -DAMINDS_EXT_DRIVES=OFF
    pi "${s}" menuoff  -DAMINDS_IMAGE_NAME=r0589-tid-mo "${R}" "${D}" -DAMINDS_DISK_MENU=OFF
    pi "${s}" simdoff  -DAMINDS_IMAGE_NAME=r0589-tid-so "${R}" "${D}" -DAMINDS_SIMD_NEON=OFF
    pi "${s}" HU       -DAMINDS_IMAGE_NAME=r0589-tid-hu "${R}" "${D}" ${H} ${U4}
    if [ "${s}" = R ]; then
        pi "${s}" Usota -DAMINDS_IMAGE_NAME=r0590-u-sota "${R}" "-DAMINDS_DISK_IMAGE=${SOTA}" -DAMINDS_UNPACED=ON
        pi "${s}" Fsota -DAMINDS_IMAGE_NAME=r0590-f "${R}" "-DAMINDS_DISK_IMAGE=${SOTA}"
    fi
    }
    if [ "${s}" = R ]; then
        git -C "${REPO}" diff --name-only "${BC}" "${RC}" -- src include tools firmware reference > "${OUT}/R/changed_files.txt"
        python3 -I -B - "${T}" "${REPO}" "${BC}" "${OUT}/R/changed_files.txt" > "${OUT}/R/frozen_view.out" 2>&1 <<'PY'
import sys, subprocess
root, repo, bc, lst = sys.argv[1:5]
sys.path.insert(0, root + "/tests")
import r0542_frozen_view as V
ALLOWED = ["src/hal/rpi4/CMakeLists.txt", "src/hal/rpi4/main.c"]
bad = 0
files = [l.strip() for l in open(lst) if l.strip()]
print("files that differ between B and R under src/ include/ tools/ firmware/ reference/: %s" % files)
extra = sorted(set(files) - set(ALLOWED))
if extra:
    print("FAIL  files outside the release's two differ: %s" % extra); bad += 1
rel = "src/hal/rpi4/CMakeLists.txt"
r = open(root + "/" + rel, "rb").read()
b = subprocess.run(["git", "-C", repo, "show", "%s:%s" % (bc, rel)], capture_output=True).stdout
rv = V.pre_r0542(root, rel, r)
sv = dict(V.R0589_DECLARED); V.R0589_DECLARED.clear()   # B has no R0589 layer to take off
bv = V.pre_r0542(root, rel, b); V.R0589_DECLARED.update(sv)
ok = rv is not None and bv is not None and rv == bv
print("%-5s %s: R's frozen view %s B's, byte for byte (R0589's layer off at R only)" % ("OK" if ok else "FAIL", rel, "==" if ok else "!="))
bad += not ok
rel = "src/hal/rpi4/main.c"
r = open(root + "/" + rel, "rb").read()
b = subprocess.run(["git", "-C", repo, "show", "%s:%s" % (bc, rel)], capture_output=True).stdout
rv = V.pre_r0542(root, rel, r); bv = V.pre_r0542(root, rel, b)
ok = rv is not None and bv is not None and V.off_view(rv.decode()) == V.off_view(bv.decode())
print("%-5s %s: the frozen view (the declared layers off, AM_CORES* resolved OFF; no R0589 layer) of R %s B's" % ("OK" if ok else "FAIL", rel, "==" if ok else "!="))
bad += not ok
sys.exit(1 if bad else 0)
PY
        echo $? > "${OUT}/R/frozen_view.rc"
    fi
}
echo "=== build_identity_r0589.sh: B ${BC:0:12}, R ${RC:0:12}; SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH}; -j${J}; T=${T}${ONLY:+; only${ONLY}} ==="
echo "  toolchain: $(aarch64-none-elf-gcc --version | head -1) (${TCBIN}); cmake: $(cmake --version | head -1)"
echo "  R's shipped image (its state file's 'What ships'): ${SHIP_IMG}, sha256 ${SHIP_SHA}, built here as ${SHIP_NAME}"
case "${OUT}" in */r0589*) for x in "${OUT}/B" "${OUT}/R"; do [ -e "${x}" ] && rm -r -- "${x}"; done;; *) [ -e "${OUT}/B" ] || [ -e "${OUT}/R" ] && { echo "[FAIL] ${OUT} holds B/ or R/ and its name has no r0589: not mine to clear"; exit 2; };; esac
side B "${BC}"
side R "${RC}"
clean
norm() { python3 -I -B -c 'import re,sys; sys.stdout.buffer.write(re.sub(rb"[0-9a-f]{40}", b"<id>", open(sys.argv[1],"rb").read()))' "$1"; }
GUARD="${REPO}/releases/R0589_Unpaced_Capacity/tests/target/check_not_shipped_r0589.sh"
echo "=== U: the images the option must not change (AT-3, AU-1) ==="
for c in ${UCFGS}; do
    want "${c}" || continue
    for f in kernel8.img aminds_rpi4_boot.elf; do
        a="${OUT}/B/${c}/${f}"; r="${OUT}/R/${c}/${f}"
        if [ -f "${a}" ] && [ -f "${r}" ] && cmp -s "${a}" "${r}"; then pass "U ${c} ${f} cmp-identical at B and R, $(stat -c %s "${r}") B, sha256 $(sha256sum "${r}" | cut -d' ' -f1)"
        elif [ -f "${a}" ] && [ -f "${r}" ] && case "${c}" in H|W|HU) cmp -s <(norm "${a}") <(norm "${r}");; *) false;; esac; then pass "U ${c} ${f} identical at B and R with the 40-hex build identity normalised (ADR-0084 D16.3)"
        elif [ -f "${OUT}/B/${c}/refused" ] && [ -f "${OUT}/R/${c}/refused" ]; then pass "U ${c}: refused at B and at R alike"; break
        else fail "U ${c} ${f} differs or is missing (B $(sha256sum "${a}" 2>/dev/null | cut -d' ' -f1), R $(sha256sum "${r}" 2>/dev/null | cut -d' ' -f1))"; fi
    done
    if [ -f "${OUT}/R/${c}/kernel8.img" ]; then
        grep -qF -- "-- R0589 unpaced: OFF" "${OUT}/R/${c}/cfg.log" && grep -qF "AMINDS_UNPACED:BOOL=OFF" "${OUT}/R/${c}/CMakeCache.txt" && bash "${GUARD}" "${OUT}/R/${c}/kernel8.img" > /dev/null \
            && pass "U ${c}: R's configure says 'R0589 unpaced: OFF', its cache OFF, the delivery guard passes it" || fail "U ${c}: R's witness, cache or guard is not OFF"
    fi
done
echo "=== SHIP: R's F is the shipped image of the commit built at (F5, AU-9) ==="
if want F; then
    got="$(sha256sum "${OUT}/R/F/kernel8.img" 2>/dev/null | cut -d' ' -f1)"
    [ "${got}" = "${SHIP_SHA}" ] && pass "SHIP R's F (${SHIP_NAME}) has ${SHIP_IMG}'s sha256 ${SHIP_SHA}" || fail "SHIP R's F is ${got:-missing}, not ${SHIP_IMG}'s ${SHIP_SHA}: STOP, the question returns to him"
    if [ -f "${SHIP_FILE}" ]; then cmp -s "${OUT}/R/F/kernel8.img" "${SHIP_FILE}" && pass "SHIP cmp-identical to ${SHIP_FILE} (read only)" || fail "SHIP differs from ${SHIP_FILE}"
    else info "SHIP ${SHIP_FILE} is not present: the sha256 above is the proof"; fi
    bash "${GUARD}" "${OUT}/R/F/kernel8.img" && pass "AT-4 the delivery guard passes R's F (exit 0)" || fail "AT-4 the delivery guard refuses R's F"
fi
echo "=== X: the unpaced image and its OFF twin, at R (AU-3, AU-4, AT-2, AT-2b, AT-4, AT-7) ==="
if want Usota && want Fsota; then
    u="${OUT}/R/Usota"; f="${OUT}/R/Fsota"
    bu="$(grep -oaE '=== Aminds IMAGE: [^]]*\]' "${u}/kernel8.img" 2>/dev/null | head -1)"
    bf="$(grep -oaE '=== Aminds IMAGE: [^]]*\]' "${f}/kernel8.img" 2>/dev/null | head -1)"
    exp="$(echo "${bf}" | sed 's/r0590-f \[/r0590-u-sota [/; s/ flip-cut=on / flip-cut=on unpaced=on /')"
    echo "      U: ${bu}"
    echo "      F: ${bf}"
    [ -n "${bu}" ] && [ "${bu}" = "${exp}" ] && pass "AU-4 Usota's banner is Fsota's with ' unpaced=on' after 'flip-cut=on' (and its own name)" || fail "AU-4 Usota's banner is not Fsota's plus the token"
    grep -qF -- "-- R0589 unpaced: ON" "${u}/cfg.log" && pass "AU-1 Usota's configure says 'R0589 unpaced: ON'" || fail "AU-1 Usota's witness"
    bash "${GUARD}" "${u}/kernel8.img" > "${OUT}/R/guard_usota.txt"; r=$?
    [ "${r}" = 1 ] && pass "AT-4 the delivery guard REFUSES Usota (exit 1): $(cat "${OUT}/R/guard_usota.txt" | cut -c1-120)" || fail "AT-4 the delivery guard did not refuse Usota (exit ${r})"
    bash "${GUARD}" "${f}/kernel8.img" > /dev/null && pass "AT-4 the delivery guard passes Fsota" || fail "AT-4 the delivery guard refuses Fsota"
    python3 -I -B "${REPO}/releases/R0589_Unpaced_Capacity/tests/host/check_elf_r0589.py" --on "${u}/aminds_rpi4_boot.elf" --off "${f}/aminds_rpi4_boot.elf" --objdump "${TCBIN}/aarch64-none-elf-objdump" > "${OUT}/R/elf_at2.txt" 2>&1; r=$?
    sed 's/^/      /' "${OUT}/R/elf_at2.txt"
    [ "${r}" = 0 ] && pass "AT-2 the wait's deadline compare is gone in Usota and kept in Fsota (AT-2b's list above, F3)" || fail "AT-2 (check_elf_r0589.py rc ${r})"
    RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" RPI4_READELF="${TCBIN}/aarch64-none-elf-readelf" \
        bash "${REPO}/tools/check_rpi4_boot_image.sh" "${u}/aminds_rpi4_boot.elf" "${u}/kernel8.img" > "${OUT}/R/boot_image_usota.txt" 2>&1; r=$?
    [ "${r}" = 0 ] && pass "AT-7 tools/check_rpi4_boot_image.sh on Usota (the FP/SIMD scan by its banner's rule): $(grep -c '\[PASS\]' "${OUT}/R/boot_image_usota.txt") PASS, 0 FAIL; $(grep -m1 'SIMD rule:' "${OUT}/R/boot_image_usota.txt" | sed 's/^ *//')" \
        || fail "AT-7 check_rpi4_boot_image.sh on Usota: $(grep -m1 '\[FAIL\]' "${OUT}/R/boot_image_usota.txt" | cut -c1-160)"
    echo "      sizes: Usota kernel8.img $(stat -c %s "${u}/kernel8.img") B, Fsota $(stat -c %s "${f}/kernel8.img") B; sha256 Usota $(sha256sum "${u}/kernel8.img" | cut -c1-16)..., Fsota $(sha256sum "${f}/kernel8.img" | cut -c1-16)..."
fi
if [ -z "${ONLY}" ]; then
    echo "=== V: the frozen view and the changed files ==="
    sed 's/^/  /' "${OUT}/R/frozen_view.out"
    [ "$(cat "${OUT}/R/frozen_view.rc" 2>/dev/null)" = 0 ] && pass "V the board CMakeLists' frozen view is B's at R (R0589_DECLARED), main.c's OFF view is B's (no layer, F6), only the two files differ" || fail "V (see above)"
fi
echo "build_identity_r0589: $([ "${FAIL}" = 0 ] && echo PASS || echo FAIL)"
exit "${FAIL}"
