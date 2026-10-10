#!/usr/bin/env bash
#
# R0539 (specs/smp_flip.md 6.1; ADR-0078 D6.1, RATIFIED by Francesco 2026-10-10, "A-Q1: sì; C1 a; C8 ramo") - THE FOUR IMAGES OF THE BENCHMARK SITTING.
#
#   S  the Kickstart bench image BEFORE the flip: built from the R0538 base commit (2f9bf3c6, tests/host/base_commit.txt), extracted with `git archive`;
#      no -DAMINDS_SMP argument (the base's default is OFF), image name r0539-bench-s.
#   F  the same configuration AFTER the flip: built from the R0539 commit given as the first argument, extracted with `git archive`;
#      no -DAMINDS_SMP argument (R0539's default is ON), image name r0539-bench-f.
#   Two titles (the diskette is a configure-time name): "State of the Art (Spaceballs).adf" and "Capricorn One (Cydonia).adf".
#   Every build with -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF (the recipe of R0537's sitting, minus the SMP options).
#
# Usage:  bash build_bench_images.sh <R0539-commit> [out-dir]
#   <R0539-commit>  the commit (or tree) the F images are built from. It MUST be committed: the sitting records its hash with the sha256 values.
#   out-dir         where the four FRESH build directories go (default: the repository root, where build-*/ is ignored by git and the ROM placement
#                   rule of src/hal/rpi4/CMakeLists.txt accepts it). The sources are extracted into a temporary directory outside every repository.
#
# Build directories (spec 6.1; each is removed first - a directory configured before R0539 holds AMINDS_SMP:BOOL=OFF and cmake would keep it, 6.7 hazard 1):
#   build-r0539-s-sota   build-r0539-s-capricorn   build-r0539-f-sota   build-r0539-f-capricorn
#
# It checks what it can without the board: the F configure prints 'R0535 secondary release: ON', the S configure 'R0535 secondary release: OFF'; the F image
# holds the banner token ' smp=on' and none of smp-fault-test / smp-bar / line-profile; the S image holds no 'smp=' token; and each S image equals, by hash,
# the S row recorded in tests/host/baseline_hashes.txt (the base's own build of the same recipe - the identity script's (e)). It prints, for the run sheet,
# the size and sha256 of the four kernel8.img as rows of the table of NEXT_BENCH_SITTING.md, and writes the same to <out-dir>/bench_images.txt (not committed).
#
# The Kickstart ROM is read in place (never copied into a tree that git tracks). The Arm toolchain must be installed (aarch64-none-elf-gcc).
set -u
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "${HERE}" rev-parse --show-toplevel)"
FC="${1:?usage: build_bench_images.sh <R0539-commit> [out-dir]}"
OUT="$(cd "${2:-${REPO}}" && pwd)"
BASEC="$(cat "${HERE}/../host/base_commit.txt")"
BASELINE="${HERE}/../host/baseline_hashes.txt"
ROM="${AMINDS_KICKSTART_ROM:-/home/francesco/Amiga_ROM/Kickstart_v1.3_Rev_34.005_A500.rom}"
TCBIN="${RPI4_TOOLCHAIN_BIN:-${HOME}/.local/opt/arm-gnu-toolchain-15.2.rel1-aarch64-aarch64-none-elf/bin}"
export PATH="${TCBIN}:${PATH}"
SOTA="State of the Art (Spaceballs).adf"
CAPR="Capricorn One (Cydonia).adf"
DIRS="src include third_party tools firmware reference"
FAIL=0
[ -f "${ROM}" ] || { echo "[FAIL] the Kickstart ROM is required and not present: ${ROM}"; exit 2; }
command -v aarch64-none-elf-gcc >/dev/null || { echo "[FAIL] aarch64-none-elf-gcc not found (RPI4_TOOLCHAIN_BIN=${TCBIN})"; exit 2; }
git -C "${REPO}" rev-parse --verify "${BASEC}^{commit}" >/dev/null 2>&1 || { echo "[FAIL] the base commit ${BASEC} is not in ${REPO}"; exit 2; }
FT="$(git -C "${REPO}" rev-parse --verify "${FC}^{tree}" 2>/dev/null)" || { echo "[FAIL] ${FC} is not a commit or tree of ${REPO}"; exit 2; }
FCOMMIT="$(git -C "${REPO}" rev-parse --verify "${FC}^{commit}" 2>/dev/null || echo "(a tree, not a commit: ${FT})")"
X="$(mktemp -d "${TMPDIR:-/tmp}/r0539_bench.XXXXXX")"            # outside every repository
trap 'rm -rf "${X}"' EXIT
mkdir -p "${X}/s" "${X}/f"
git -C "${REPO}" archive "${BASEC}" -- ${DIRS} | tar -x -C "${X}/s"
git -C "${REPO}" archive "${FC}" -- ${DIRS} | tar -x -C "${X}/f"
echo "=== R0539 benchmark images: S from ${BASEC} (git archive), F from ${FCOMMIT} (git archive); build directories in ${OUT} ==="

build() {   # build <arm: s|f> <title-key> <diskette>
    local arm="$1" key="$2" disk="$3"
    local d="${OUT}/build-r0539-${arm}-${key}" t="${X}/${arm}"
    rm -rf "${d}"
    cmake -B "${d}" -S "${t}/src/hal/rpi4" -DCMAKE_TOOLCHAIN_FILE="${t}/tools/rpi4-baremetal.toolchain.cmake" \
          "-DAMINDS_KICKSTART_ROM=${ROM}" "-DAMINDS_IMAGE_NAME=r0539-bench-${arm}" "-DAMINDS_DISK_IMAGE=${disk}" \
          -DAMINDS_VSYNC_PROBE=OFF -DAMINDS_VSYNC_ALIGN=OFF > "${d}.cfg.log" 2>&1 || { echo "[FAIL] configure ${d}"; tail -6 "${d}.cfg.log"; exit 2; }
    cmake --build "${d}" -j4 > "${d}.build.log" 2>&1 || { echo "[FAIL] build ${d}"; tail -6 "${d}.build.log"; exit 2; }
    echo "${d}"
}
ROWS=""
n=0
for spec in "s|sota|${SOTA}" "f|sota|${SOTA}" "f|capricorn|${CAPR}" "s|capricorn|${CAPR}"; do      # the sitting's order S F F S
    arm="${spec%%|*}"; rest="${spec#*|}"; key="${rest%%|*}"; disk="${rest#*|}"
    n=$((n + 1))
    d="$(build "${arm}" "${key}" "${disk}")" || exit 2
    img="${d}/kernel8.img"
    sha="$(sha256sum "${img}" | cut -d' ' -f1)"; size="$(stat -c %s "${img}")"
    if [ "${arm}" = f ]; then
        grep -q "R0535 secondary release: ON" "${d}.cfg.log" && echo "  [PASS] boot ${n} F ${key}: the configure prints 'R0535 secondary release: ON'" || { echo "  [FAIL] boot ${n} F ${key}: the configure does not print 'R0535 secondary release: ON'"; FAIL=1; }
        grep -qa " smp=on" "${img}" && echo "  [PASS] boot ${n} F ${key}: the image holds the banner token ' smp=on'" || { echo "  [FAIL] boot ${n} F ${key}: no ' smp=on' in the image"; FAIL=1; }
        if grep -qaE "smp-fault-test=on|smp-bar=on|line-profile=on" "${img}"; then echo "  [FAIL] boot ${n} F ${key}: a research token is in the image"; FAIL=1
        else echo "  [PASS] boot ${n} F ${key}: no research token (smp-fault-test, smp-bar, line-profile)"; fi
    else
        grep -q "R0535 secondary release: OFF" "${d}.cfg.log" && echo "  [PASS] boot ${n} S ${key}: the configure prints 'R0535 secondary release: OFF'" || { echo "  [FAIL] boot ${n} S ${key}: the configure does not print 'R0535 secondary release: OFF'"; FAIL=1; }
        if grep -qa "smp=" "${img}"; then echo "  [FAIL] boot ${n} S ${key}: an 'smp=' token is in the image"; FAIL=1; else echo "  [PASS] boot ${n} S ${key}: no 'smp=' token in the image"; fi
        row="s-$([ "${key}" = sota ] && echo sota || echo capr)"
        if [ -f "${BASELINE}" ]; then
            want="$(grep "^${row} kernel8.img" "${BASELINE}" | cut -d' ' -f3)"
            if [ "${want}" = "${sha}" ]; then echo "  [PASS] boot ${n} S ${key}: equals the base's own build of the recipe (baseline_hashes.txt ${row})"
            else echo "  [FAIL] boot ${n} S ${key}: differs from baseline_hashes.txt ${row} (${want:0:16}...)"; FAIL=1; fi
        fi
    fi
    ROWS="${ROWS}| **${n}** | **$(echo "${arm}" | tr a-z A-Z)** | \`${d}/kernel8.img\` | ${size} | \`${sha:0:16}…\` (\`${sha}\`) | \`${disk}\` |
"
done
{
    echo "R0539 benchmark images - F commit ${FCOMMIT}; S commit ${BASEC}; built $(date -u +%Y-%m-%dT%H:%M:%SZ)"
    echo "| avvio | arm | kernel da copiare come kernel8.img | byte | sha256 | disco |"
    printf '%s' "${ROWS}"
} | tee "${OUT}/bench_images.txt"
[ "${FAIL}" -eq 0 ] && echo "BENCH IMAGES OK (written ${OUT}/bench_images.txt)" || echo "BENCH IMAGES: A CHECK FAILED"
exit "${FAIL}"
