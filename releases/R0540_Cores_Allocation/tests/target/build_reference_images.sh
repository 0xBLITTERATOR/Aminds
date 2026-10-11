#!/usr/bin/env bash
#
# R0540 (specs/reference_baseline.md section 3; ADR-0079 D7, RATIFIED by Francesco 2026-10-11, "A-Q2: (i); A-Q3: (a); A-Q1: sì a tutti i
# gruppi, 256; Manifest: (a).") - THE REFERENCE BOARD-IMAGE RECIPE, AND THE SIX IMAGES OF THE BASELINE SITTING (R F F R R F).
#
#   R  a Reference board image: the HAL commit of reference_hal_commit.txt (40be259d: "the last commit whose machine tree equals the named
#      Reference's, and whose status line carries the ` vs:` token", ADR-0079 D7.1) PLUS the patches of reference/corrections/ (name order,
#      each sha256 pinned by reference/MANIFEST.sha256), extracted by `git archive` into a mktemp directory OUTSIDE EVERY REPOSITORY, and
#      PROVED EQUAL to reference/ by `diff -r` over src/machine and include/aminds, by file counts and by the manifest's hashes (stage 4)
#      before anything is built. Image name r0540-bench-r.
#   F  the shipped image: `git archive <F-commit>`, built with the same options. Image name r0540-bench-f (the same length).
#
# The patches are applied with `patch -p1 --fuzz=0` (a dry run first, then the application), NEVER with git's own apply command: the Gate 1
# prototype found that command reporting success and changing nothing inside a work tree that has an enclosing repository (an extract under a
# git-ignored directory), and only the identity proof caught it (ADR-0079 Context 5 (a), D7.2; register row R-REF-APPLY). The identity proof is
# therefore inside the recipe, and a recipe that cannot show it does not build. Stage 3 also refuses an extract that lies inside a work tree
# (fail closed on the TMPDIR dependence the specification names, section 3 [rev 2: N3]).
#
# Usage:  bash build_reference_images.sh <F-commit> [out-dir]      the six images (needs the Kickstart ROM and the Arm toolchain)
#         bash build_reference_images.sh --identity-only           stages 0-4 only, no ROM, no toolchain (exit 0 IDENTITY: PASS, 1 a failure)
#   <F-commit>  the commit the F images are built from (main at Gate 3); it is recorded with the hashes.
#   out-dir     where the six FRESH build directories go (default: the repository root, where build-*/ is ignored by git and the ROM placement
#               rule of src/hal/rpi4/CMakeLists.txt accepts it). Each build directory is removed first.
# Environment: AMINDS_KICKSTART_ROM (default below; read in place, never copied), RPI4_TOOLCHAIN_BIN (default below), TMPDIR (the extract's
#   parent; it must lie outside every repository), R0540_REPO (the repository; default: the one holding this file - a test's scratch copy sets it).
#
# Stages (every check prints [PASS] or [FAIL]; the first [FAIL] stops: exit 2, or exit 1 with --identity-only; in stage 5 every check of the
# image at hand is printed, then a failure stops the recipe before the next image):
#   0 preconditions   1 the Reference is itself intact (tests/check_reference_frozen.sh)   2 the patches and their manifest hashes
#   3 extract and apply   4 the identity proof (IDENTITY: PASS ...; its output is committed as reference_identity.out)
#   5 the six images in the sitting's order, each checked (banner text, configure lines, research tokens, the arm's own boot-image check),
#     one table row each (bytes, sha256) to stdout and to <out-dir>/bench_images.txt
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
IDONLY=0
ARGS=()
for a in "$@"; do
    if [ "${a}" = "--identity-only" ]; then IDONLY=1; else ARGS+=("${a}"); fi
done
RC_FAIL=2
[ "${IDONLY}" -eq 1 ] && RC_FAIL=1
fail() { echo "[FAIL] $*"; exit "${RC_FAIL}"; }
pass() { echo "[PASS] $*"; }
REPO="${R0540_REPO:-$(git -C "${HERE}" rev-parse --show-toplevel 2>/dev/null)}"
[ -n "${REPO}" ] && [ -d "${REPO}/reference" ] || fail "stage 0: the repository is not found (R0540_REPO=${R0540_REPO:-unset})"
if [ "${IDONLY}" -eq 0 ]; then
    [ "${#ARGS[@]}" -ge 1 ] || { echo "usage: build_reference_images.sh <F-commit> [out-dir] | --identity-only"; exit 2; }
    FC="${ARGS[0]}"
    OUT="$(cd "${ARGS[1]:-${REPO}}" && pwd)" || fail "stage 0: out-dir ${ARGS[1]:-} does not exist"
fi
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
DIRS_R="src include third_party tools firmware tests/execution/frozen"
DIRS_F="src include third_party tools firmware tests/execution/frozen reference"
GRAMMAR="${HERE}/../host/check_reference_grammar.sh"
name_of() {     # the image names: equal length (13 characters), so the banner's position in the image does not differ by arm
    case "$1" in
        r) echo "r0540-bench-r" ;;
        f) echo "r0540-bench-f" ;;
    esac
}
tree_of() {     # the arm's extracted tree (stage 3: the Reference at ${X}/ref; stage 5: the F commit at ${X}/f)
    case "$1" in
        r) echo "${X}/ref" ;;
        f) echo "${X}/f" ;;
    esac
}
# The sitting's order R F F R R F (ADR-0079 D7.4): arm | key | stop t (s) | the diskette's configure-time name
ORDER=(
    "r|sota|180|State of the Art (Spaceballs).adf"
    "f|sota|180|State of the Art (Spaceballs).adf"
    "f|capricorn|205|Capricorn One (Cydonia).adf"
    "r|capricorn|205|Capricorn One (Cydonia).adf"
    "r|wb13|200|Wb13_1.adf"
    "f|wb13|200|Wb13_1.adf"
)

echo "=== R0540 Reference board-image recipe (ADR-0079 D7)$([ "${IDONLY}" -eq 1 ] && echo ': --identity-only, stages 0-4') ==="
# ---------------------------------------------------------------------------------------------------------------- stage 0
command -v patch >/dev/null 2>&1 || fail "stage 0: 'patch' is not installed (no fallback to any other way of applying a patch)"
pass "stage 0: patch is installed"
REF_HAL="$(grep -v '^#' "${HERE}/reference_hal_commit.txt" | grep -m1 .)"
git -C "${REPO}" rev-parse --verify -q "${REF_HAL}^{commit}" >/dev/null 2>&1 || fail "stage 0: the HAL commit '${REF_HAL}' is not a commit of the repository"
pass "stage 0: the HAL commit ${REF_HAL} (reference_hal_commit.txt) is a commit of the repository"
NAMED=$(sed -n 's/^\*\*Named commit: `\([0-9a-f]*\)`.*/\1/p' "${REPO}/reference/README.md" | head -1)
[ -n "${NAMED}" ] || fail "stage 0: no named commit in reference/README.md"
git -C "${REPO}" diff --quiet "${NAMED}" "${REF_HAL}" -- src/machine include/aminds || fail "stage 0: the machine tree of ${REF_HAL} differs from the named commit ${NAMED}'s"
pass "stage 0: the machine tree (src/machine, include/aminds) of ${REF_HAL} equals the named commit ${NAMED}'s (git diff empty)"
if git -C "${TMPDIR:-/tmp}" rev-parse --is-inside-work-tree >/dev/null 2>&1; then     # stage 1's own check and stage 3 extract under TMPDIR
    fail "stage 0: TMPDIR=${TMPDIR:-/tmp} lies inside a repository's work tree; it must lie outside every repository (R-REF-APPLY)"
fi
pass "stage 0: TMPDIR lies outside every repository"
if [ "${IDONLY}" -eq 0 ]; then
    [ -f "${ROM}" ] || fail "stage 0: the Kickstart ROM is required and not present: ${ROM}"
    pass "stage 0: the Kickstart ROM is present (read in place): ${ROM}"
    command -v aarch64-none-elf-gcc >/dev/null 2>&1 || fail "stage 0: aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"
    pass "stage 0: the Arm toolchain is on PATH (${TCBIN})"
    FCOMMIT="$(git -C "${REPO}" rev-parse --verify -q "${FC}^{commit}" 2>/dev/null)" || fail "stage 0: the F commit '${FC}' is not a commit of the repository"
    pass "stage 0: the F commit ${FCOMMIT} is a commit of the repository"
fi

# ---------------------------------------------------------------------------------------------------------------- stage 1
FROZEN_OUT="$(bash "${REPO}/tests/check_reference_frozen.sh" 2>&1)" || { echo "${FROZEN_OUT}" | sed 's/^/    /'; fail "stage 1: tests/check_reference_frozen.sh fails"; }
pass "stage 1: tests/check_reference_frozen.sh: $(echo "${FROZEN_OUT}" | tail -1)"

# ---------------------------------------------------------------------------------------------------------------- stage 2
mapfile -t PATCHES < <(cd "${REPO}/reference/corrections" && ls -1 -- *.patch | LC_ALL=C sort)
[ "${#PATCHES[@]}" -ge 1 ] || fail "stage 2: no patch in reference/corrections/"
N_README=$(grep -c '^| `corrections/[^`]*` | `[0-9a-f]\{64\}`' "${REPO}/reference/README.md")
[ "${N_README}" -eq "${#PATCHES[@]}" ] || fail "stage 2: ${#PATCHES[@]} patch(es) in reference/corrections/, ${N_README} in the README's correction list"
PREFIXES=""
for p in "${PATCHES[@]}"; do
    have="$(sha256sum "${REPO}/reference/corrections/${p}" | cut -d' ' -f1)"
    want="$(awk -v f="corrections/${p}" '$2 == f {print $1}' "${REPO}/reference/MANIFEST.sha256")"
    [ -n "${want}" ] && [ "${have}" = "${want}" ] || fail "stage 2: ${p}: sha256 ${have} differs from its line in reference/MANIFEST.sha256 (${want:-none})"
    pass "stage 2: ${p}: sha256 ${have} equals its line in reference/MANIFEST.sha256"
    PREFIXES="${PREFIXES:+${PREFIXES},}${have:0:8}"
done
pass "stage 2: ${#PATCHES[@]} patch(es) in name order (${PATCHES[*]}), as many as the README's correction list"

# ---------------------------------------------------------------------------------------------------------------- stage 3
X="$(mktemp -d "${TMPDIR:-/tmp}/r0540_ref.XXXXXX")" || fail "stage 3: mktemp failed"
trap 'rm -rf "${X}"' EXIT
X="$(cd "${X}" && pwd)"                 # absolute, whatever TMPDIR is: CMAKE_TOOLCHAIN_FILE must be an absolute path (R0123's lesson)
if git -C "${X}" rev-parse --is-inside-work-tree >/dev/null 2>&1; then
    fail "stage 3: the extract directory lies inside a repository's work tree (TMPDIR=${TMPDIR:-/tmp}); it must lie outside every repository (R-REF-APPLY)"
fi
pass "stage 3: the extract directory lies outside every repository"
mkdir -p "${X}/ref"
git -C "${REPO}" archive "${REF_HAL}" -- ${DIRS_R} | tar -x -C "${X}/ref"
PS=("${PIPESTATUS[@]}")
[ "${PS[0]}" -eq 0 ] && [ "${PS[1]}" -eq 0 ] || fail "stage 3: git archive ${REF_HAL} | tar failed"
pass "stage 3: ${REF_HAL} extracted by git archive (${DIRS_R})"
for p in "${PATCHES[@]}"; do
    P="${REPO}/reference/corrections/${p}"
    ( cd "${X}/ref" && patch -p1 --fuzz=0 --dry-run < "$P" ) >/dev/null 2>&1 && ( cd "${X}/ref" && patch -p1 --fuzz=0 < "$P" ) >/dev/null 2>&1 \
        || fail "stage 3: ${p} does not apply with patch -p1 --fuzz=0 to ${REF_HAL} plus the patches before it"
    pass "stage 3: ${p} applied with patch -p1 --fuzz=0 (dry run first)"
done

# ---------------------------------------------------------------------------------------------------------------- stage 4
diff -r "${X}/ref/src/machine" "${REPO}/reference/src/machine" >/dev/null 2>&1 || fail "stage 4: diff -r src/machine: the extract differs from reference/src/machine"
pass "stage 4: diff -r src/machine against reference/src/machine is empty"
diff -r "${X}/ref/include/aminds" "${REPO}/reference/include/aminds" >/dev/null 2>&1 || fail "stage 4: diff -r include/aminds: the extract differs from reference/include/aminds"
pass "stage 4: diff -r include/aminds against reference/include/aminds is empty"
NM_X=$(find "${X}/ref/src/machine" -type f | wc -l); NM_R=$(find "${REPO}/reference/src/machine" -type f | wc -l)
NI_X=$(find "${X}/ref/include/aminds" -type f | wc -l); NI_R=$(find "${REPO}/reference/include/aminds" -type f | wc -l)
[ "${NM_X}" -eq "${NM_R}" ] && [ "${NI_X}" -eq "${NI_R}" ] || fail "stage 4: file counts differ: src/machine ${NM_X} vs ${NM_R}, include/aminds ${NI_X} vs ${NI_R}"
pass "stage 4: file counts agree: src/machine ${NM_X} = ${NM_R}, include/aminds ${NI_X} = ${NI_R}"
NMAN=0
while IFS= read -r f; do
    rel="${f#"${X}/ref/"}"
    want="$(awk -v f="${rel}" '$2 == f {print $1}' "${REPO}/reference/MANIFEST.sha256")"
    have="$(sha256sum "${f}" | cut -d' ' -f1)"
    [ -n "${want}" ] && [ "${have}" = "${want}" ] || fail "stage 4: ${rel}: sha256 ${have} differs from reference/MANIFEST.sha256 (${want:-not listed})"
    NMAN=$((NMAN + 1))
done < <(find "${X}/ref/src/machine" "${X}/ref/include/aminds" -type f | LC_ALL=C sort)
NLIST=$(awk '$2 ~ /^(src|include)\// {n++} END {print n + 0}' "${REPO}/reference/MANIFEST.sha256")
[ "${NMAN}" -eq "${NLIST}" ] || fail "stage 4: ${NMAN} extracted files hashed, the manifest lists ${NLIST} under src/ and include/"
pass "stage 4: every one of the ${NMAN} extracted files hashes to its line in reference/MANIFEST.sha256"
echo "IDENTITY: PASS named=${NAMED} hal=${REF_HAL} patches=${PREFIXES} machine_files=${NM_X} include_files=${NI_X} manifest=ok"
[ "${IDONLY}" -eq 1 ] && exit 0

# ---------------------------------------------------------------------------------------------------------------- stage 5
mkdir -p "${X}/f"
git -C "${REPO}" archive "${FCOMMIT}" -- ${DIRS_F} | tar -x -C "${X}/f"
PS=("${PIPESTATUS[@]}")
[ "${PS[0]}" -eq 0 ] && [ "${PS[1]}" -eq 0 ] || fail "stage 5: git archive ${FCOMMIT} | tar failed"
pass "stage 5: F commit ${FCOMMIT} extracted by git archive (${DIRS_F})"
echo "=== stage 5: six images, R from ${REF_HAL} + ${#PATCHES[@]} correction(s), F from ${FCOMMIT}; build directories in ${OUT} ==="
TOOLS_ENV=(RPI4_OBJDUMP="${TCBIN}/aarch64-none-elf-objdump" RPI4_NM="${TCBIN}/aarch64-none-elf-nm" RPI4_READELF="${TCBIN}/aarch64-none-elf-readelf")
FAIL=0
check() {   # check <condition-exit-code> <message>
    if [ "$1" -eq 0 ]; then echo "  [PASS] $2"; else echo "  [FAIL] $2"; FAIL=1; fi
}
ROWS=""
n=0
for spec in "${ORDER[@]}"; do
    IFS='|' read -r arm key stop disk <<< "${spec}"
    n=$((n + 1))
    t="$(tree_of "${arm}")"
    d="${OUT}/build-r0540-${arm}-${key}"
    A="$(echo "${arm}" | tr a-z A-Z)"
    rm -rf "${d}"
    mkdir -p "${d}"
    cmake -B "${d}" -S "${t}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${t}/tools/rpi4-baremetal.toolchain.cmake" \
          "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_IMAGE_NAME=$(name_of "${arm}")" "-DAMINDS_DISK_IMAGE=${disk}" \
          -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF > "${d}/r0540.cfg.log" 2>&1 || { tail -8 "${d}/r0540.cfg.log"; fail "boot ${n} ${A} ${key}: configure ${d}"; }
    cmake --build "${d}" -j4 > "${d}/r0540.build.log" 2>&1 || { tail -8 "${d}/r0540.build.log"; fail "boot ${n} ${A} ${key}: build ${d}"; }
    img="${d}/kernel8.img"
    elf="${d}/aminds_rpi4_boot.elf"
    [ -f "${img}" ] && [ -f "${elf}" ] || fail "boot ${n} ${A} ${key}: no kernel8.img or ELF in ${d}"
    S="$(strings -a "${img}")"
    echo "boot ${n} ${A} ${key} (${d}):"
    check "$(echo "${S}" | grep -qxF "$(name_of "${arm}")"; echo $?)" "boot ${n} ${A} ${key}: the image holds its name $(name_of "${arm}")"
    check "$(grep -qF "R0478 diskette: ${disk}" "${d}/r0540.cfg.log"; echo $?)" "boot ${n} ${A} ${key}: the configure prints 'R0478 diskette: ${disk}'"
    if [ "${arm}" = r ]; then
        check "$(echo "${S}" | grep -qxF "layout=default kickstart=yes music=on stages=off disk=${disk}"; echo $?)" "boot ${n} R ${key}: the banner config is 'layout=default kickstart=yes music=on stages=off disk=${disk}'"
        check "$(echo "${S}" | grep -qF " smp="; [ $? -ne 0 ]; echo $?)" "boot ${n} R ${key}: no ' smp=' in the image"
        check "$(echo "${S}" | grep -qF "pmu: "; [ $? -ne 0 ]; echo $?)" "boot ${n} R ${key}: no 'pmu: ' in the image"
        check "$(grep -qF "R0535 secondary release" "${d}/r0540.cfg.log"; [ $? -ne 0 ]; echo $?)" "boot ${n} R ${key}: the configure prints no 'R0535 secondary release' line"
    else
        check "$(grep -qF "R0535 secondary release: ON" "${d}/r0540.cfg.log"; echo $?)" "boot ${n} F ${key}: the configure prints 'R0535 secondary release: ON'"
        check "$(echo "${S}" | grep -qF " smp=on"; echo $?)" "boot ${n} F ${key}: the image holds the banner token ' smp=on'"
        check "$(echo "${S}" | grep -qE "smp-fault-test=on|smp-bar=on|line-profile=on"; [ $? -ne 0 ]; echo $?)" "boot ${n} F ${key}: no research token (smp-fault-test, smp-bar, line-profile)"
        check "$(echo "${S}" | grep -qxF "layout=default kickstart=yes music=on stages=off smp=on disk=${disk}"; echo $?)" "boot ${n} F ${key}: the banner config is 'layout=default kickstart=yes music=on stages=off smp=on disk=${disk}'"
    fi
    # the status-line grammar the rule script reads, against the image's own strings (R-REF-LINE: read, not yet observed on a capture)
    miss="$(bash "${GRAMMAR}" --keys "${A}" | while IFS= read -r k; do grep -qaF -- "${k}" "${img}" || echo "'${k}'"; done)"     # the image's bytes: strings(1) drops runs under 4 characters
    check "$([ -z "${miss}" ]; echo $?)" "boot ${n} ${A} ${key}: every literal key of the ${A} status-line grammar is in the image${miss:+ (missing: ${miss})}"
    extra="$(bash "${GRAMMAR}" --absent-keys "${A}" | while IFS= read -r k; do grep -qaF -- "${k}" "${img}" && echo "'${k}'"; done)"
    check "$([ -z "${extra}" ]; echo $?)" "boot ${n} ${A} ${key}: no key of the other arm's grammar alone is in the image${extra:+ (present: ${extra})}"
    env "${TOOLS_ENV[@]}" bash "${t}/tools/check_rpi4_boot_image.sh" "${elf}" "${img}" > "${d}/r0540.bootcheck.log" 2>&1
    brc=$?
    np=$(grep -c '\[PASS\]' "${d}/r0540.bootcheck.log"); nf=$(grep -c '\[FAIL\]' "${d}/r0540.bootcheck.log")
    check "$([ "${brc}" -eq 0 ] && [ "${nf}" -eq 0 ] && [ "${np}" -gt 0 ]; echo $?)" "boot ${n} ${A} ${key}: tools/check_rpi4_boot_image.sh of the arm's own tree: ${np} PASS, ${nf} FAIL (exit ${brc})"
    sha="$(sha256sum "${img}" | cut -d' ' -f1)"; size="$(stat -c %s "${img}")"
    [ "${FAIL}" -eq 0 ] || fail "boot ${n} ${A} ${key}: a per-image check failed (above); no image after it is built"
    ROWS="${ROWS}| **${n}** | **${A}** | \`build-r0540-${arm}-${key}/kernel8.img\` | ${size} | \`${sha}\` | \`${disk}\` | \`logs/r0540_${n}_${arm}_${key}.log\` | \`t=${stop}s\` |
"
done
{
    echo "R0540 baseline images - F commit ${FCOMMIT}; R = ${REF_HAL} + ${PATCHES[*]} (named ${NAMED}; IDENTITY: PASS patches=${PREFIXES}); built $(date -u +%Y-%m-%dT%H:%M:%SZ); build directories in ${OUT}"
    echo "| boot | arm | kernel8.img | bytes | sha256 | diskette | capture | stop |"
    echo "|---|---|---|---|---|---|---|---|"
    printf '%s' "${ROWS}"
} | tee "${OUT}/bench_images.txt"
if [ "${FAIL}" -eq 0 ]; then echo "REFERENCE BASELINE IMAGES OK (written ${OUT}/bench_images.txt)"; exit 0; fi
echo "REFERENCE BASELINE IMAGES: A CHECK FAILED"
exit 2
